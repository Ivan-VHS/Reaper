package org.ivanvhs.bav;

import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.nio.ByteBuffer;
import java.nio.charset.CharacterCodingException;
import java.nio.charset.CodingErrorAction;
import java.nio.charset.StandardCharsets;
import java.nio.file.FileVisitResult;
import java.nio.file.Files;
import java.nio.file.LinkOption;
import java.nio.file.StandardOpenOption;
import java.nio.file.Path;
import java.nio.file.SimpleFileVisitor;
import java.nio.file.StandardOpenOption;
import java.nio.file.attribute.BasicFileAttributes;
import java.text.Normalizer;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.Comparator;
import java.util.HashMap;
import java.util.HashSet;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Locale;
import java.util.Map;
import java.util.Set;
import java.util.concurrent.ArrayBlockingQueue;
import java.util.concurrent.ExecutionException;
import java.util.concurrent.Future;
import java.util.concurrent.ThreadPoolExecutor;
import java.util.concurrent.TimeUnit;
import java.util.regex.Matcher;
import java.util.regex.Pattern;

import javax.tools.Diagnostic;
import javax.tools.DiagnosticCollector;
import javax.tools.JavaCompiler;
import javax.tools.JavaFileObject;
import javax.tools.SimpleJavaFileObject;
import javax.tools.StandardJavaFileManager;
import javax.tools.ToolProvider;

/**
 * BAV Java Guard: deterministic, read-only source and repository inspection.
 *
 * Java files are parsed with the public JDK compiler tree API. The parser
 * does not resolve project classes, run annotation processors, compile
 * inspected sources, load project classes, or execute project code.
 */
public final class Bav {
    private static final String VERSION = "1.1.0";
    private static final int MAX_FILES = 5_000;
    private static final int MAX_DIRECTORIES = 5_000;
    private static final int MAX_FINDINGS = 10_000;
    private static final long MAX_FILE_BYTES = 2L * 1024L * 1024L;
    private static final long MAX_TOTAL_BYTES = 50L * 1024L * 1024L;

    private static final Set<String> EXCLUDED_DIRECTORIES = Set.of(
            ".git", ".venv", "venv", "__pycache__", "build", "dist",
            "node_modules", ".pytest_cache", ".mypy_cache", "coverage",
            ".idea", ".gradle", "target", ".next", ".cache"
    );
    private static final Set<String> TEXT_SUFFIXES = Set.of(
            ".py", ".pyi", ".c", ".h", ".cc", ".cpp", ".cxx", ".hpp", ".hxx",
            ".js", ".jsx", ".ts", ".tsx", ".mjs", ".cjs", ".java", ".jsp",
            ".jspx", ".tag", ".tagx", ".kt", ".kts", ".groovy", ".gradle",
            ".rs", ".go", ".cs", ".swift", ".sh", ".ps1", ".bat", ".cmd",
            ".yml", ".yaml", ".json", ".jsonc", ".toml", ".ini", ".cfg",
            ".conf", ".xml", ".xsd", ".xsl", ".wsdl", ".html", ".css",
            ".scss", ".md", ".mdx", ".rst", ".txt", ".properties", ".cmake",
            ".sql", ".graphql", ".proto", ".lua", ".make"
    );
    private static final Set<String> TEXT_NAMES = Set.of(
            ".env", ".env.example", ".gitignore", ".gitattributes",
            ".editorconfig", "Dockerfile", "Makefile", "CMakeLists.txt",
            "requirements.txt", "CODEOWNERS", "LICENSE", "SECURITY.md",
            "pom.xml", "build.gradle", "build.gradle.kts", "settings.gradle",
            "settings.gradle.kts", "gradle.properties", "mvnw", "gradlew"
    );
    private static final Pattern CREDENTIAL_PREFIX = Pattern.compile(
            "(?i)(?:AKIA[0-9A-Z]{16}|gh[pousr]_[A-Za-z0-9]{20,}|"
                    + "xox[baprs]-[A-Za-z0-9-]{16,}|"
                    + "-----BEGIN (?:RSA |EC |OPENSSH )?PRIVATE KEY-----)"
    );
    private static final Pattern SECRET_ASSIGNMENT = Pattern.compile(
            "(?i)\\b(?:api[_-]?key|access[_-]?token|client[_-]?secret|password|secret)"
                    + "\\s*[:=]\\s*[\\\"'][^\\\"']{12,}[\\\"']"
    );
    private static final Pattern CONFLICT_MARKER = Pattern.compile(
            "^\\s*(?:<{7}|>{7})(?:\\s|$)|^\\s*={7}\\s*$"
    );
    private static final Set<Integer> HIDDEN_CODEPOINTS = Set.of(
            0x061C, 0x200B, 0x200C, 0x200D, 0x200E, 0x200F,
            0x202A, 0x202B, 0x202C, 0x202D, 0x202E,
            0x2066, 0x2067, 0x2068, 0x2069
    );

    private static final Map<String, Rule> RULES = Map.ofEntries(
            Map.entry("BAV-J-001", new Rule("BAV-J-001", "critical", "block",
                    "Remove the credential, revoke or rotate it, and move secrets to a dedicated secret store.")),
            Map.entry("BAV-J-002", new Rule("BAV-J-002", "high", "review",
                    "Replace shell-like process construction with a narrowly scoped API and fixed argument vectors.")),
            Map.entry("BAV-J-003", new Rule("BAV-J-003", "high", "review",
                    "Avoid native Java object deserialization for untrusted data; use a bounded, schema-driven format.")),
            Map.entry("BAV-J-004", new Rule("BAV-J-004", "high", "review",
                    "Disable external entities and external DTD/schema access, enable secure processing, and fail closed.")),
            Map.entry("BAV-J-005", new Rule("BAV-J-005", "high", "review",
                    "Use normal certificate-chain and hostname verification; never accept every peer.")),
            Map.entry("BAV-J-006", new Rule("BAV-J-006", "high", "review",
                    "Use modern, explicitly configured cryptographic algorithms and authenticated modes.")),
            Map.entry("BAV-J-007", new Rule("BAV-J-007", "high", "review",
                    "Use PreparedStatement parameters; do not concatenate untrusted values into SQL.")),
            Map.entry("BAV-J-008", new Rule("BAV-J-008", "high", "review",
                    "Resolve source-integrity findings and inspect files that exceeded the scanner's bounded limits.")),
            Map.entry("BAV-J-009", new Rule("BAV-J-009", "high", "review",
                    "Constrain reflection and dynamic class loading to an explicit allowlist and trusted code origin.")),
            Map.entry("BAV-J-010", new Rule("BAV-J-010", "high", "review",
                    "Avoid evaluating untrusted scripts; use a restricted, purpose-built expression language.")),
            Map.entry("BAV-J-011", new Rule("BAV-J-011", "high", "review",
                    "Validate and encode directory-service names and filters; restrict remote naming providers.")),
            Map.entry("BAV-J-012", new Rule("BAV-J-012", "high", "review",
                    "Review native library loading, pin trusted libraries, and verify their provenance before loading.")),
            Map.entry("BAV-J-013", new Rule("BAV-J-013", "high", "review",
                    "Use TLS 1.2 or newer and modern cipher suites; reject obsolete protocol versions.")),
            Map.entry("BAV-J-014", new Rule("BAV-J-014", "high", "review",
                    "Avoid polymorphic or XML/YAML object deserialization unless subtype validation is explicitly enforced."))
    );

    private Bav() {}

    public record Finding(
            String ruleId,
            String severity,
            String enforcement,
            String path,
            Integer line,
            String message,
            String remediation
    ) {
        Map<String, Object> toMap() {
            Map<String, Object> value = new LinkedHashMap<>();
            value.put("rule_id", ruleId);
            value.put("severity", severity);
            value.put("enforcement", enforcement);
            value.put("path", path);
            value.put("line", line);
            value.put("message", message);
            value.put("remediation", remediation);
            return value;
        }
    }

    private record FileEntry(Path path, String relative, boolean symbolicLink, boolean regularFile, long size) {}

    private record FileResult(long bytesScanned, int textFiles, List<Finding> findings) {}

    private record Rule(String id, String severity, String enforcement, String remediation) {}

    private static final Map<String, Rule> RULES = Map.ofEntries(
            Map.entry("BAV-J-001", new Rule("BAV-J-001", "critical", "block",
                    "Remove the credential, revoke or rotate it, and move secrets to a dedicated secret store.")),
            Map.entry("BAV-J-002", new Rule("BAV-J-002", "high", "review",
                    "Replace shell-like process construction with a narrowly scoped API and fixed argument vectors.")),
            Map.entry("BAV-J-003", new Rule("BAV-J-003", "high", "review",
                    "Avoid native Java object deserialization for untrusted data; use a bounded, schema-driven format.")),
            Map.entry("BAV-J-004", new Rule("BAV-J-004", "high", "review",
                    "Disable external entities and external DTD/schema access, enable secure processing, and fail closed.")),
            Map.entry("BAV-J-005", new Rule("BAV-J-005", "high", "review",
                    "Use normal certificate-chain and hostname verification; never accept every peer.")),
            Map.entry("BAV-J-006", new Rule("BAV-J-006", "high", "review",
                    "Use modern, explicitly configured cryptographic algorithms and authenticated modes.")),
            Map.entry("BAV-J-007", new Rule("BAV-J-007", "high", "review",
                    "Use PreparedStatement parameters; do not concatenate untrusted values into SQL.")),
            Map.entry("BAV-J-008", new Rule("BAV-J-008", "high", "review",
                    "Normalize archive entry paths and verify they remain inside the extraction root.")),
            Map.entry("BAV-J-009", new Rule("BAV-J-009", "medium", "review",
                    "Re-scan after the file is stable and keep oversized or changing inputs explicitly marked as incomplete."))
    );

    public static Map<String, Object> scan(Path requestedRoot) throws IOException {
        Path root = requestedRoot.toRealPath();
        if (!Files.isDirectory(root, LinkOption.NOFOLLOW_LINKS)) {
            throw new IOException("scan root is not a directory");
        }

        List<FileEntry> paths = new ArrayList<>();
        List<Finding> findings = new ArrayList<>();
        Map<String, String> normalizedPaths = new HashMap<>();
        long totalBytes = 0L;
        long scannedBytes = 0L;
        int textFiles = 0;
        int nonTextFiles = 0;
        int oversizedTextFiles = 0;

        Files.walkFileTree(root, new SimpleFileVisitor<>() {
            @Override
            public FileVisitResult preVisitDirectory(Path dir, BasicFileAttributes attrs) throws IOException {
                if (!dir.equals(root) && ++directoryCount[0] > MAX_DIRECTORIES) {
                    throw new IOException("workspace exceeds the BAV Java directory-count limit");
                }
                if (!dir.equals(root) && EXCLUDED_DIRECTORIES.contains(dir.getFileName().toString())) {
                    return FileVisitResult.SKIP_SUBTREE;
                }
                return FileVisitResult.CONTINUE;
            }

            @Override
            public FileVisitResult visitFile(Path file, BasicFileAttributes attrs) throws IOException {
                if (paths.size() >= MAX_FILES) {
                    throw new IOException("workspace exceeds the BAV Java file-count limit");
                }
                String relative = root.relativize(file).toString().replace('\\', '/');
                paths.add(new FileEntry(file, relative, attrs.isSymbolicLink(),
                        attrs.isRegularFile(), attrs.size()));
                return FileVisitResult.CONTINUE;
            }
        });
        paths.sort(Comparator.comparing(FileEntry::relative));

        List<FileEntry> textEntries = new ArrayList<>();
        for (FileEntry entry : paths) {
            String relative = entry.relative();
            if (entry.symbolicLink()) {
                add(findings, "BAV-J-008", relative, null,
                        "symbolic link requires explicit trust-boundary review");
                continue;
            }
            if (!entry.regularFile()) {
                continue;
            }

            String canonical = Normalizer.normalize(relative, Normalizer.Form.NFC).toLowerCase(Locale.ROOT);
            String previous = normalizedPaths.putIfAbsent(canonical, relative);
            if (previous != null && !previous.equals(relative)) {
                add(findings, "BAV-J-008", relative, null,
                        "path collides with " + previous + " after case-insensitive Unicode normalization");
            }
            if (containsReservedWindowsName(relative)) {
                add(findings, "BAV-J-008", relative, null, "reserved Windows device name in path");
            }

            long size = entry.size();
            if (size < 0L || size > MAX_TOTAL_BYTES - totalBytes) {
                throw new IOException("workspace exceeds the BAV Java total-byte limit");
            }
            totalBytes += size;

            if (!isTextFile(entry.path())) {
                nonTextFiles++;
                continue;
            }
            if (size > MAX_FILE_BYTES) {
                oversizedTextFiles++;
                add(findings, "BAV-J-009", relative, null,
                        "text file exceeds the per-file inspection limit; content coverage is incomplete");
                continue;
            }
            textEntries.add(entry);
        }

        textEntries.sort(Comparator
                .comparingInt((FileEntry entry) -> isPriorityPath(entry.relative()) ? 0 : 1)
                .thenComparing(FileEntry::relative));
        int priorityPaths = (int) textEntries.stream()
                .filter(entry -> isPriorityPath(entry.relative())).count();
        int workers = Math.min(maxWorkerCount(), Math.max(1, textEntries.size()));
        int queueCapacity = Math.max(1, workers * 2);
        ThreadPoolExecutor executor = new ThreadPoolExecutor(
                workers, workers, 0L, TimeUnit.MILLISECONDS,
                new ArrayBlockingQueue<>(queueCapacity),
                new ThreadPoolExecutor.CallerRunsPolicy());
        List<Future<FileResult>> tasks = new ArrayList<>(textEntries.size());

        try {
            for (FileEntry entry : textEntries) {
                tasks.add(executor.submit(() -> inspectTextFile(entry)));
            }
            executor.shutdown();

            for (Future<FileResult> task : tasks) {
                FileResult result = task.get();
                scannedBytes += result.bytesScanned();
                textFiles += result.textFiles();
                findings.addAll(result.findings());
            }
        } catch (InterruptedException exception) {
            executor.shutdownNow();
            Thread.currentThread().interrupt();
            throw new IOException("BAV Java Guard scan was interrupted", exception);
        } catch (ExecutionException exception) {
            executor.shutdownNow();
            Throwable cause = exception.getCause();
            throw new IOException("BAV Java Guard could not inspect an input safely",
                    cause == null ? exception : cause);
        } finally {
            if (!executor.isTerminated()) {
                executor.shutdownNow();
            }
        }

        findings.sort(Comparator.comparing(Finding::path)
                .thenComparing(finding -> finding.line() == null ? 0 : finding.line())
                .thenComparing(Finding::ruleId)
                .thenComparing(Finding::message));

        int risk = 0;
        boolean blocked = false;
        for (Finding finding : findings) {
            risk += switch (finding.severity()) {
                case "critical" -> 25;
                case "high" -> 12;
                case "medium" -> 5;
                default -> 1;
            };
            blocked |= finding.enforcement().equals("block");
        }
        risk = Math.min(100, risk);
        String verdict = blocked ? "blocked" : (findings.isEmpty() ? "clear" : "review");

        Map<String, Object> report = new LinkedHashMap<>();
        report.put("schema", "bav.java.scan.v1");
        report.put("scanner", Map.of("name", "BAV Java Guard", "version", VERSION));
        report.put("verdict", verdict);
        report.put("risk_score", risk);
        report.put("findings_count", findings.size());
        report.put("findings", findings.stream().map(Finding::toMap).toList());
        report.put("policy", Map.of("rule_prefix", "BAV-J-", "rules_total", RULES.size(),
                "read_only", true, "project_code_execution", false,
                "java_analysis", "JDK compiler AST parse; no project classpath or annotation processing"));
        report.put("scan", Map.of("tracked_paths", paths.size(), "text_files_scanned", textFiles,
                "bytes_scanned", scannedBytes, "total_workspace_bytes", totalBytes,
                "non_text_files_skipped", nonTextFiles, "oversized_text_files", oversizedTextFiles));
        report.put("sensors", Map.of(
                "architecture", "compound-eye.v1",
                "panoramic_paths", paths.size(),
                "parallel_workers", workers,
                "bounded_queue_capacity", queueCapacity,
                "priority_control_plane_paths", priorityPaths,
                "backpressure", "caller-runs",
                "deterministic_findings_order", true,
                "read_only", true));
        return report;
    }

    private static int maxWorkerCount() {
        return Math.max(1, Math.min(8, Runtime.getRuntime().availableProcessors()));
    }

    private static boolean isPriorityPath(String relative) {
        String path = relative.replace('\\', '/').toLowerCase(Locale.ROOT);
        String name = path.substring(path.lastIndexOf('/') + 1);
        return path.startsWith(".github/workflows/")
                || path.startsWith(".gitlab/ci/")
                || path.startsWith(".circleci/")
                || path.startsWith("security/")
                || path.startsWith("reaper/security/")
                || Set.of("pyproject.toml", "setup.py", "setup.cfg", "requirements.txt",
                        "pom.xml", "build.gradle", "build.gradle.kts", "settings.gradle",
                        "settings.gradle.kts", "package.json", "package-lock.json",
                        "cargo.toml", "cargo.lock", "go.mod", "go.sum", "cmakelists.txt",
                        "dockerfile", "makefile").contains(name)
                || name.endsWith(".lock");
    }

    private static FileResult inspectTextFile(FileEntry entry) throws IOException {
        List<Finding> findings = new ArrayList<>();
        BasicFileAttributes before = Files.readAttributes(
                entry.path(), BasicFileAttributes.class, LinkOption.NOFOLLOW_LINKS);
        if (before.isSymbolicLink() || !before.isRegularFile()) {
            add(findings, "BAV-J-008", entry.relative(), null,
                    "file type changed before inspection; input was not followed");
            return new FileResult(0L, 0, List.copyOf(findings));
        }
        if (before.size() > MAX_FILE_BYTES) {
            add(findings, "BAV-J-009", entry.relative(), null,
                    "text file grew beyond the per-file inspection limit; content coverage is incomplete");
            return new FileResult(0L, 0, List.copyOf(findings));
        }

        byte[] raw;
        try (InputStream input = Files.newInputStream(
                    entry.path(), StandardOpenOption.READ, LinkOption.NOFOLLOW_LINKS);
             ByteArrayOutputStream output = new ByteArrayOutputStream(
                    (int) Math.min(before.size(), 64L * 1024L))) {
            byte[] buffer = new byte[8192];
            int read;
            while ((read = input.read(buffer)) != -1) {
                if (output.size() > MAX_FILE_BYTES - read) {
                    add(findings, "BAV-J-009", entry.relative(), null,
                            "text file grew beyond the per-file inspection limit; content coverage is incomplete");
                    return new FileResult(output.size(), 0, List.copyOf(findings));
                }
                output.write(buffer, 0, read);
            }
            raw = output.toByteArray();
        }

        BasicFileAttributes after = Files.readAttributes(
                entry.path(), BasicFileAttributes.class, LinkOption.NOFOLLOW_LINKS);
        Object beforeKey = before.fileKey();
        Object afterKey = after.fileKey();
        boolean identityChanged = beforeKey != null && afterKey != null && !beforeKey.equals(afterKey);
        boolean changedDuringRead = after.isSymbolicLink() || !after.isRegularFile()
                || identityChanged
                || before.size() != after.size()
                || !before.lastModifiedTime().equals(after.lastModifiedTime())
                || raw.length != after.size();
        if (changedDuringRead) {
            add(findings, "BAV-J-009", entry.relative(), null,
                    "file changed during inspection; result is incomplete and requires a stable rescan");
            return new FileResult(raw.length, 0, List.copyOf(findings));
        }

        String source;
        try {
            source = StandardCharsets.UTF_8.newDecoder()
                    .onMalformedInput(CodingErrorAction.REPORT)
                    .onUnmappableCharacter(CodingErrorAction.REPORT)
                    .decode(ByteBuffer.wrap(raw)).toString();
        } catch (CharacterCodingException exception) {
            add(findings, "BAV-J-008", entry.relative(), null, "text source is not valid UTF-8");
            return new FileResult(raw.length, 0, List.copyOf(findings));
        }

        inspectText(source, entry.relative(), findings);
        if (entry.relative().toLowerCase(Locale.ROOT).endsWith(".java")) {
            inspectJava(source, entry.relative(), findings);
        }
        return new FileResult(raw.length, 1, List.copyOf(findings));
    }

    private static void inspectText(String source, String path, List<Finding> findings) {
        if (source.indexOf('\0') >= 0) {
            add(findings, "BAV-J-008", path, null, "NUL byte detected in text source");
            return;
        }

        int crlf = 0;
        int loneLf = 0;
        int loneCr = 0;
        for (int i = 0; i < source.length(); i++) {
            char current = source.charAt(i);
            if (current == '\r') {
                if (i + 1 < source.length() && source.charAt(i + 1) == '\n') {
                    crlf++;
                    i++;
                } else {
                    loneCr++;
                }
            } else if (current == '\n') {
                loneLf++;
            }
        }
        if ((crlf > 0 && loneLf > 0) || (crlf > 0 && loneCr > 0) || (loneLf > 0 && loneCr > 0)) {
            add(findings, "BAV-J-008", path, null, "mixed CRLF/LF/CR line endings");
        }

        String[] lines = source.split("\\R", -1);
        for (int index = 0; index < lines.length; index++) {
            String line = lines[index];
            int lineNumber = index + 1;
            if (CONFLICT_MARKER.matcher(line).find()) {
                add(findings, "BAV-J-008", path, lineNumber, "unresolved merge-conflict marker");
            }
            Matcher credential = CREDENTIAL_PREFIX.matcher(line);
            Matcher assignment = SECRET_ASSIGNMENT.matcher(line);
            if (credential.find() || assignment.find()) {
                add(findings, "BAV-J-001", path, lineNumber,
                        "credential-like value or private-key marker detected; value redacted");
            }
        }

        int line = 1;
        for (int offset = 0; offset < source.length();) {
            int point = source.codePointAt(offset);
            if (HIDDEN_CODEPOINTS.contains(point) || (point == 0xFEFF && offset > 0)) {
                add(findings, "BAV-J-008", path, line,
                        String.format(Locale.ROOT, "hidden direction/zero-width character U+%04X", point));
                break;
            }
            if (point == '\n') line++;
            offset += Character.charCount(point);
        }
    }

    private static void inspectJava(String source, String path, List<Finding> findings) throws IOException {
        JavaCompiler compiler = ToolProvider.getSystemJavaCompiler();
        if (compiler == null) {
            add(findings, "BAV-J-008", path, null,
                    "JDK compiler API is unavailable; Java AST analysis could not run");
            return;
        }

        DiagnosticCollector<JavaFileObject> diagnostics = new DiagnosticCollector<>();
        try (StandardJavaFileManager fileManager =
                     compiler.getStandardFileManager(diagnostics, Locale.ROOT, StandardCharsets.UTF_8)) {
            JavaFileObject input = new StringJavaFileObject(source);
            List<String> options = List.of("--release", "17", "-proc:none", "-Xlint:none");
            JavacTask task = (JavacTask) compiler.getTask(
                    null, fileManager, diagnostics, options, null, List.of(input));

            for (CompilationUnitTree unit : task.parse()) {
                Trees trees = Trees.instance(task);
                JavaAstScanner scanner = new JavaAstScanner(path, unit, trees.getSourcePositions(),
                        source, findings);
                scanner.scan(unit, null);
                scanner.finish();
            }

            boolean syntaxErrors = diagnostics.getDiagnostics().stream()
                    .anyMatch(diagnostic -> diagnostic.getKind() == Diagnostic.Kind.ERROR);
            if (syntaxErrors) {
                add(findings, "BAV-J-008", path, null,
                        "Java parser reported syntax errors; AST security analysis may be incomplete");
            }
        } catch (RuntimeException | IOException exception) {
            add(findings, "BAV-J-008", path, null,
                    "Java AST parsing failed safely; inspect source syntax and JDK compatibility");
        }
    }

    private static final class StringJavaFileObject extends SimpleJavaFileObject {
        private final String source;

        StringJavaFileObject(String source) {
            super(URI.create("string:///BavInput.java"), JavaFileObject.Kind.SOURCE);
            this.source = source;
        }

        @Override
        public CharSequence getCharContent(boolean ignoreEncodingErrors) {
            return source;
        }
    }

    private static final class JavaAstScanner extends TreePathScanner<Void, Void> {
        private final String path;
        private final CompilationUnitTree unit;
        private final SourcePositions positions;
        private final String source;
        private final List<Finding> findings;
        private final Set<String> emitted = new HashSet<>();
        private final Set<String> objectInputVariables = new HashSet<>();
        private boolean hasObjectInputStream;
        private boolean hasNamingApi;
        private boolean hasScriptApi;
        private boolean hasXmlFactory;
        private boolean secureXmlProcessing;
        private boolean externalDtdRestricted;
        private boolean externalSchemaRestricted;
        private boolean archivePathResolved;
        private boolean archiveContainmentChecked;

        JavaAstScanner(String path, CompilationUnitTree unit, SourcePositions positions,
                       String source, List<Finding> findings) {
            this.path = path;
            this.unit = unit;
            this.positions = positions;
            this.source = source;
            this.findings = findings;
            for (ImportTree item : unit.getImports()) {
                String imported = item.getQualifiedIdentifier().toString();
                hasObjectInputStream |= imported.endsWith("ObjectInputStream") || imported.endsWith(".*");
                hasNamingApi |= imported.startsWith("javax.naming.") || imported.startsWith("jakarta.naming.");
                hasScriptApi |= imported.startsWith("javax.script.") || imported.startsWith("jdk.nashorn.");
            }
        }

        @Override
        public Void visitVariable(VariableTree node, Void unused) {
            String type = node.getType() == null ? "" : node.getType().toString();
            if (type.endsWith("ObjectInputStream")) {
                objectInputVariables.add(node.getName().toString());
                hasObjectInputStream = true;
            }
            return super.visitVariable(node, unused);
        }

        @Override
        public Void visitNewClass(NewClassTree node, Void unused) {
            String type = node.getIdentifier().toString();
            if (type.endsWith("ObjectInputStream")) {
                hasObjectInputStream = true;
            }
            if (type.endsWith("ProcessBuilder")) {
                emit("BAV-J-002", node, "ProcessBuilder construction requires an explicit command and environment review");
            }
            if (type.endsWith("XMLDecoder")) {
                emit("BAV-J-014", node, "XMLDecoder creates Java objects from XML input");
            }
            return super.visitNewClass(node, unused);
        }

        @Override
        public Void visitMethodInvocation(MethodInvocationTree node, Void unused) {
            ExpressionTree receiverTree = null;
            String method = node.getMethodSelect().toString();
            String receiver = "";
            if (node.getMethodSelect() instanceof MemberSelectTree select) {
                method = select.getIdentifier().toString();
                receiverTree = select.getExpression();
                receiver = receiverTree.toString();
            }

            if (method.equals("exec") && receiver.contains("Runtime")) {
                emit("BAV-J-002", node, "Runtime process execution API requires a security review");
            }
            if (method.equals("readObject") && hasObjectInputStream
                    && (objectInputVariables.contains(receiver) || receiver.contains("ObjectInputStream"))) {
                emit("BAV-J-003", node, "ObjectInputStream.readObject can instantiate attacker-controlled object graphs");
            }

            if ((method.equals("prepareStatement") || method.equals("executeQuery")
                    || method.equals("executeUpdate") || method.equals("execute"))
                    && node.getArguments().stream().anyMatch(JavaAstScanner::containsAddition)) {
                emit("BAV-J-007", node, "SQL execution argument contains string concatenation");
            }

            if ((method.equals("forName") && receiver.endsWith("Class"))
                    || (method.equals("loadClass") && receiver.contains("ClassLoader"))
                    || ((method.equals("setAccessible") || method.equals("invoke"))
                    && (receiver.contains("Method") || receiver.contains("Field")))) {
                emit("BAV-J-009", node, "reflection or dynamic class loading requires an explicit trust-boundary review");
            }

            if (method.equals("eval") && (hasScriptApi || receiver.contains("ScriptEngine"))) {
                emit("BAV-J-010", node, "script engine evaluation requires an explicit untrusted-input review");
            }

            if (method.equals("lookup") && (hasNamingApi || receiver.contains("Context"))) {
                emit("BAV-J-011", node, "JNDI or naming lookup requires validation of names and provider trust");
            }

            if ((method.equals("loadLibrary") || method.equals("load"))
                    && (receiver.equals("System") || receiver.endsWith(".System"))) {
                emit("BAV-J-012", node, "native library loading crosses the Java/native trust boundary");
            }

            if (method.equals("getInstance")) {
                String algorithm = firstStringArgument(node);
                String normalized = algorithm.toUpperCase(Locale.ROOT).replace(" ", "");
                if ((receiver.endsWith("MessageDigest")
                        && Set.of("MD2", "MD5", "SHA", "SHA1", "SHA-1").contains(normalized))
                        || (receiver.endsWith("Cipher") && isWeakCipher(normalized))) {
                    emit("BAV-J-006", node, "weak digest, cipher, or unauthenticated crypto mode selected: " + normalized);
                }
                if (receiver.endsWith("SSLContext")
                        && Set.of("SSL", "SSLV3", "TLSV1", "TLSV1.0", "TLSV1.1").contains(normalized)) {
                    emit("BAV-J-013", node, "obsolete TLS/SSL protocol selected: " + normalized);
                }
            }

            if (method.equals("setEnabledProtocols")
                    && node.getArguments().stream().anyMatch(JavaAstScanner::containsObsoleteTlsLiteral)) {
                emit("BAV-J-013", node, "obsolete TLS/SSL protocol enabled explicitly");
            }

            if (method.equals("newInstance") && isXmlFactory(receiver)) {
                hasXmlFactory = true;
            }
            if (method.equals("setFeature") || method.equals("setAttribute") || method.equals("setProperty")) {
                String arguments = node.getArguments().toString().toLowerCase(Locale.ROOT);
                if (arguments.contains("feature_secure_processing")) secureXmlProcessing = true;
                if (arguments.contains("access_external_dtd") || arguments.contains("support_dtd")
                        || arguments.contains("is_supporting_external_entities")) externalDtdRestricted = true;
                if (arguments.contains("access_external_schema")) externalSchemaRestricted = true;
            }

            if (method.equals("resolve") && node.getArguments().stream()
                    .anyMatch(argument -> argument.toString().contains("getName"))) {
                archivePathResolved = true;
            }
            if (method.equals("startsWith")) {
                archiveContainmentChecked = true;
            }

            if (method.equals("fromXML") && receiver.contains("XStream")) {
                emit("BAV-J-014", node, "XStream XML object deserialization requires a strict type allowlist");
            }
            if (method.equals("load") && receiver.endsWith("Yaml")) {
                emit("BAV-J-014", node, "YAML object construction requires safe schema-only loading");
            }
            if (method.equals("activateDefaultTyping") || method.equals("enableDefaultTyping")) {
                emit("BAV-J-014", node, "Jackson default polymorphic typing can enable unsafe object construction");
            }

            return super.visitMethodInvocation(node, unused);
        }

        @Override
        public Void visitMethod(MethodTree node, Void unused) {
            String name = node.getName().toString();
            if (name.equals("verify") && source.contains("HostnameVerifier") && returnsTrue(node)) {
                emit("BAV-J-005", node, "HostnameVerifier implementation accepts every certificate hostname");
            }
            if (name.equals("checkServerTrusted") && source.contains("X509TrustManager")
                    && node.getBody() != null && node.getBody().getStatements().isEmpty()) {
                emit("BAV-J-005", node, "X509TrustManager.checkServerTrusted is empty");
            }
            return super.visitMethod(node, unused);
        }

        void finish() {
            if (hasXmlFactory && !(secureXmlProcessing && externalDtdRestricted && externalSchemaRestricted)) {
                emit("BAV-J-004", unit, "XML parser factory lacks visible secure-processing and external-access restrictions");
            }
            if (archivePathResolved && !archiveContainmentChecked) {
                emit("BAV-J-008", unit, "archive entry path resolution lacks a visible extraction-root containment check");
            }
        }

        private void emit(String ruleId, Tree node, String message) {
            if (!emitted.add(ruleId)) return;
            long start = positions.getStartPosition(unit, node);
            Integer line = null;
            if (start >= 0 && unit.getLineMap() != null) {
                line = Math.toIntExact(unit.getLineMap().getLineNumber(start));
            }
            add(findings, ruleId, path, line, message);
        }

        private static boolean containsAddition(Tree tree) {
            final boolean[] found = {false};
            tree.accept(new com.sun.source.util.TreeScanner<Void, Void>() {
                @Override
                public Void visitBinary(BinaryTree node, Void unused) {
                    if (node.getKind() == Tree.Kind.PLUS) found[0] = true;
                    return super.visitBinary(node, unused);
                }
            }, null);
            return found[0];
        }

        private static String firstStringArgument(MethodInvocationTree node) {
            if (node.getArguments().isEmpty()) return "";
            ExpressionTree first = node.getArguments().get(0);
            return first instanceof LiteralTree literal && literal.getValue() instanceof String value ? value : "";
        }

        private static boolean isWeakCipher(String algorithm) {
            return algorithm.equals("DES") || algorithm.startsWith("DES/")
                    || algorithm.equals("3DES") || algorithm.startsWith("DESEDE/")
                    || algorithm.equals("RC4") || algorithm.equals("ARCFOUR")
                    || algorithm.startsWith("AES/ECB");
        }

        private static boolean containsObsoleteTlsLiteral(Tree tree) {
            final boolean[] found = {false};
            tree.accept(new com.sun.source.util.TreeScanner<Void, Void>() {
                @Override
                public Void visitLiteral(LiteralTree node, Void unused) {
                    if (node.getValue() instanceof String value) {
                        String normalized = value.toUpperCase(Locale.ROOT);
                        if (normalized.equals("SSLV3") || normalized.equals("TLSV1")
                                || normalized.equals("TLSV1.0") || normalized.equals("TLSV1.1")) {
                            found[0] = true;
                        }
                    }
                    return super.visitLiteral(node, unused);
                }
            }, null);
            return found[0];
        }

        private static boolean isXmlFactory(String receiver) {
            return receiver.endsWith("DocumentBuilderFactory")
                    || receiver.endsWith("SAXParserFactory")
                    || receiver.endsWith("XMLInputFactory")
                    || receiver.endsWith("TransformerFactory");
        }

        private static boolean returnsTrue(MethodTree method) {
            if (method.getBody() == null) return false;
            final boolean[] found = {false};
            method.getBody().accept(new com.sun.source.util.TreeScanner<Void, Void>() {
                @Override
                public Void visitReturn(ReturnTree node, Void unused) {
                    if (node.getExpression() instanceof LiteralTree literal
                            && Boolean.TRUE.equals(literal.getValue())) {
                        found[0] = true;
                    }
                    return super.visitReturn(node, unused);
                }
            }, null);
            return found[0];
        }
    }

    private static void add(List<Finding> findings, String ruleId, String path,
                            Integer line, String message) {
        if (findings.size() >= MAX_FINDINGS) {
            throw new IllegalStateException("BAV finding-count limit exceeded; refusing a truncated report");
        }
        Rule rule = RULES.get(ruleId);
        if (rule == null) {
            throw new IllegalStateException("unknown BAV Java rule: " + ruleId);
        }
        findings.add(new Finding(rule.id(), rule.severity(), rule.enforcement(),
                path, line, message, rule.remediation()));
    }

    private static boolean isTextFile(Path path) {
        String name = path.getFileName().toString();
        String lower = name.toLowerCase(Locale.ROOT);
        int dot = lower.lastIndexOf('.');
        return TEXT_NAMES.contains(name) || (dot >= 0 && TEXT_SUFFIXES.contains(lower.substring(dot)));
    }

    private static boolean containsReservedWindowsName(String path) {
        Set<String> reserved = new HashSet<>(Arrays.asList("CON", "PRN", "AUX", "NUL"));
        for (int i = 1; i <= 9; i++) {
            reserved.add("COM" + i);
            reserved.add("LPT" + i);
        }
        for (String component : path.split("/")) {
            String base = component.split("\\.", 2)[0].toUpperCase(Locale.ROOT);
            if (reserved.contains(base)) return true;
        }
        return false;
    }

    private static String jsonEscape(String value) {
        StringBuilder out = new StringBuilder(value.length() + 16);
        for (int i = 0; i < value.length(); i++) {
            char c = value.charAt(i);
            switch (c) {
                case '"' -> out.append("\\\"");
                case '\\' -> out.append("\\\\");
                case '\b' -> out.append("\\b");
                case '\f' -> out.append("\\f");
                case '\n' -> out.append("\\n");
                case '\r' -> out.append("\\r");
                case '\t' -> out.append("\\t");
                default -> {
                    if (c < 0x20) out.append(String.format(Locale.ROOT, "\\u%04x", (int) c));
                    else out.append(c);
                }
            }
        }
        return out.toString();
    }

    static String toJson(Object value) {
        if (value == null) return "null";
        if (value instanceof String text) return "\"" + jsonEscape(text) + "\"";
        if (value instanceof Number || value instanceof Boolean) return value.toString();
        if (value instanceof Map<?, ?> map) {
            List<String> fields = new ArrayList<>();
            for (Map.Entry<?, ?> entry : map.entrySet()) {
                fields.add(toJson(String.valueOf(entry.getKey())) + ":" + toJson(entry.getValue()));
            }
            return "{" + String.join(",", fields) + "}";
        }
        if (value instanceof Iterable<?> iterable) {
            List<String> items = new ArrayList<>();
            for (Object item : iterable) items.add(toJson(item));
            return "[" + String.join(",", items) + "]";
        }
        return toJson(value.toString());
    }

    private static int run(String[] args) throws IOException {
        if (args.length == 0 || !args[0].equals("scan")) {
            throw new IllegalArgumentException("usage: Bav scan --root PATH");
        }
        Path root = Path.of(".").toAbsolutePath();
        for (int i = 1; i < args.length; i++) {
            if ("--root".equals(args[i]) && i + 1 < args.length) {
                root = Path.of(args[++i]);
            } else if ("--json".equals(args[i])) {
                // JSON is the only machine interface; retained for explicit callers.
            } else {
                throw new IllegalArgumentException("unknown or incomplete BAV argument: " + args[i]);
            }
        }
        Map<String, Object> report = scan(root);
        System.out.println(toJson(report));
        return "blocked".equals(report.get("verdict")) ? 2 : 0;
    }

    public static void main(String[] args) {
        try {
            int status = run(args);
            if (status != 0) System.exit(status);
        } catch (Exception exception) {
            System.err.println("BAV Java Guard failed: " + exception.getMessage());
            System.exit(2);
        }
    }
}
