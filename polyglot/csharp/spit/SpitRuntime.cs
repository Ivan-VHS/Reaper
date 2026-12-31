namespace Reaper.SPIT;

public interface ISpitService
{
    ValueTask StartAsync(CancellationToken cancellationToken);
    ValueTask StopAsync(CancellationToken cancellationToken);
}

public sealed class SpitServiceRegistry
{
    private sealed class Registration(Type serviceType, Func<object> factory)
    {
        public Type ServiceType { get; } = serviceType;
        public Func<object> Factory { get; } = factory;
        public object? Instance { get; set; }
    }

    private readonly object _gate = new();
    private readonly List<Registration> _registrations = [];
    private readonly List<ISpitService> _startedServices = [];
    private bool _started;

    public void Register<TService>(Func<TService> factory) where TService : class
    {
        ArgumentNullException.ThrowIfNull(factory);

        lock (_gate)
        {
            if (_started)
                throw new InvalidOperationException("Services cannot be registered after runtime startup.");

            if (_registrations.Any(item => item.ServiceType == typeof(TService)))
                throw new InvalidOperationException($"Service is already registered: {typeof(TService).FullName}");

            _registrations.Add(new Registration(typeof(TService), () =>
                factory() ?? throw new InvalidOperationException($"Factory returned null for {typeof(TService).FullName}.")));
        }
    }

    public TService Resolve<TService>() where TService : class
    {
        lock (_gate)
        {
            var registration = _registrations.FirstOrDefault(
                item => item.ServiceType == typeof(TService));

            if (registration is null)
                throw new KeyNotFoundException($"Service is not registered: {typeof(TService).FullName}");

            registration.Instance ??= registration.Factory();
            return (TService)registration.Instance;
        }
    }

    internal async ValueTask StartAsync(CancellationToken cancellationToken)
    {
        Registration[] registrations;

        lock (_gate)
        {
            if (_started)
                return;

            _started = true;
            registrations = _registrations.ToArray();
        }

        try
        {
            foreach (var registration in registrations)
            {
                cancellationToken.ThrowIfCancellationRequested();
                var service = Resolve(registration.ServiceType);

                if (service is not ISpitService lifecycleService)
                    continue;

                await lifecycleService.StartAsync(cancellationToken).ConfigureAwait(false);

                lock (_gate)
                    _startedServices.Add(lifecycleService);
            }
        }
        catch
        {
            await StopStartedAsync(CancellationToken.None).ConfigureAwait(false);
            lock (_gate)
                _started = false;
            throw;
        }
    }

    internal async ValueTask StopAsync(CancellationToken cancellationToken)
    {
        lock (_gate)
        {
            if (!_started)
                return;

            _started = false;
        }

        await StopStartedAsync(cancellationToken).ConfigureAwait(false);
    }

    private async ValueTask StopStartedAsync(CancellationToken cancellationToken)
    {
        List<Exception>? failures = null;

        while (true)
        {
            ISpitService? service;

            lock (_gate)
            {
                if (_startedServices.Count == 0)
                    break;

                var last = _startedServices.Count - 1;
                service = _startedServices[last];
                _startedServices.RemoveAt(last);
            }

            try
            {
                await service.StopAsync(cancellationToken).ConfigureAwait(false);
            }
            catch (Exception error)
            {
                failures ??= [];
                failures.Add(error);
            }
        }

        if (failures is not null)
            throw new AggregateException("One or more .SPIT services failed to stop.", failures);
    }

    private object Resolve(Type serviceType)
    {
        lock (_gate)
        {
            var registration = _registrations.FirstOrDefault(
                item => item.ServiceType == serviceType);

            if (registration is null)
                throw new KeyNotFoundException($"Service is not registered: {serviceType.FullName}");

            registration.Instance ??= registration.Factory();
            return registration.Instance;
        }
    }
}

public sealed class SpitBuilder
{
    private readonly List<Action<SpitServiceRegistry>> _serviceRegistrations = [];
    private SpitFrameworkCatalog _frameworkCatalog = SpitFrameworkCatalog.CreateDefault();
    private SpitProtectionPolicy _protectionPolicy = SpitProtectionPolicy.Default;
    private ISpitUiBackend? _uiBackend;
    private ISpitExecutionAuthorizer _executionAuthorizer = new SpitDenyByDefaultAuthorizer();
    private TimeSpan _toolchainTimeout = TimeSpan.FromMinutes(5);

    public SpitBuilder AddService<TService>(Func<TService> factory) where TService : class
    {
        ArgumentNullException.ThrowIfNull(factory);
        _serviceRegistrations.Add(registry => registry.Register(factory));
        return this;
    }

    public SpitBuilder WithFrameworkCatalog(SpitFrameworkCatalog catalog)
    {
        _frameworkCatalog = catalog ?? throw new ArgumentNullException(nameof(catalog));
        return this;
    }

    public SpitBuilder WithProtectionPolicy(SpitProtectionPolicy policy)
    {
        _protectionPolicy = policy ?? throw new ArgumentNullException(nameof(policy));
        return this;
    }

    public SpitBuilder WithUiBackend(ISpitUiBackend backend)
    {
        _uiBackend = backend ?? throw new ArgumentNullException(nameof(backend));
        return this;
    }

    public SpitBuilder WithExecutionAuthorizer(ISpitExecutionAuthorizer authorizer)
    {
        _executionAuthorizer = authorizer ?? throw new ArgumentNullException(nameof(authorizer));
        return this;
    }

    public SpitBuilder WithToolchainTimeout(TimeSpan timeout)
    {
        if (timeout <= TimeSpan.Zero || timeout > TimeSpan.FromHours(1))
            throw new ArgumentOutOfRangeException(nameof(timeout), "Timeout must be greater than zero and no longer than one hour.");

        _toolchainTimeout = timeout;
        return this;
    }

    public SpitRuntime Build()
    {
        var services = new SpitServiceRegistry();

        foreach (var register in _serviceRegistrations)
            register(services);

        return new SpitRuntime(
            new SpitGraphStore(),
            services,
            _frameworkCatalog,
            _protectionPolicy,
            _uiBackend,
            new SpitSdkDiscovery(),
            new SpitDotnetToolchain(_executionAuthorizer, _toolchainTimeout));
    }
}

public sealed class SpitRuntime : IAsyncDisposable
{
    private readonly ISpitUiBackend? _uiBackend;
    private bool _disposed;

    internal SpitRuntime(
        SpitGraphStore graph,
        SpitServiceRegistry services,
        SpitFrameworkCatalog frameworks,
        SpitProtectionPolicy protection,
        ISpitUiBackend? uiBackend,
        SpitSdkDiscovery sdk,
        SpitDotnetToolchain toolchain)
    {
        Graph = graph;
        Services = services;
        Frameworks = frameworks;
        Protection = protection;
        _uiBackend = uiBackend;
        Sdk = sdk;
        Toolchain = toolchain;
    }

    public SpitGraphStore Graph { get; }
    public SpitServiceRegistry Services { get; }
    public SpitFrameworkCatalog Frameworks { get; }
    public SpitProtectionPolicy Protection { get; }
    public SpitSdkDiscovery Sdk { get; }
    public SpitDotnetToolchain Toolchain { get; }

    public SpitCompassReport ExamineWorkspace(
        string workspacePath,
        SpitCompassOptions? options = null)
    {
        ThrowIfDisposed();
        return SPIT.ExamineWorkspace(workspacePath, options);
    }

    public ValueTask StartAsync(CancellationToken cancellationToken = default)
    {
        ThrowIfDisposed();
        return Services.StartAsync(cancellationToken);
    }

    public ValueTask StopAsync(CancellationToken cancellationToken = default) =>
        Services.StopAsync(cancellationToken);

    public ValueTask RenderAsync(
        SpitUiTree tree,
        CancellationToken cancellationToken = default)
    {
        ThrowIfDisposed();
        ArgumentNullException.ThrowIfNull(tree);

        if (_uiBackend is null)
            throw new InvalidOperationException("No native UI backend has been registered.");

        var validation = tree.Validate();
        if (!validation.IsValid)
            throw new InvalidOperationException(validation.Diagnostics[0].Message);

        return _uiBackend.RenderAsync(tree, cancellationToken);
    }

    public async ValueTask DisposeAsync()
    {
        if (_disposed)
            return;

        _disposed = true;
        await Services.StopAsync(CancellationToken.None).ConfigureAwait(false);
    }

    private void ThrowIfDisposed()
    {
        ObjectDisposedException.ThrowIf(_disposed, this);
    }
}
