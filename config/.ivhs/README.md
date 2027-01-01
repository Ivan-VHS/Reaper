# Sovereign repository operations

This repository carries a self-contained copy of the Ivan-VHS sovereignty tool.
The manifest at `.ivhs/sovereign.json` records the current remote identity and
the operational contract. The implementation is kept in
`tools/ivhs_sovereign.py`; its tests run independently of the project toolchain.

## Audit the checkout

Run from any directory inside this repository:

```sh
python3 tools/ivhs_sovereign.py audit
python3 -m unittest discover -s tests -p 'test_ivhs_sovereign.py' -v
```

The audit checks that the Git working-tree root, origin host and owner/repository
identity agree with the committed manifest. It reports whether the checkout is
shallow and whether the working tree is clean. It does not print remote URLs or
credentials.

Bundle creation refuses shallow clones and dirty working trees; fetch complete history and commit or move untracked work before creating a full offline snapshot.

## Create an offline backup

A Git bundle contains the repository's reachable refs and objects and can be
stored without a running Git server:

```sh
BACKUP_DIR="${IVHS_BACKUP_DIR:-$HOME/ivhs-backups}/$(basename "$PWD")"
mkdir -p "$BACKUP_DIR"
python3 tools/ivhs_sovereign.py bundle --output "$BACKUP_DIR/$(basename "$PWD").bundle"
sha256sum --check "$BACKUP_DIR/$(basename "$PWD").bundle.sha256"
git bundle verify "$BACKUP_DIR/$(basename "$PWD").bundle"
```

Set `IVHS_BACKUP_DIR` to a directory on separate encrypted storage (the default
is `$HOME/ivhs-backups`). Keep access restricted and test restoration on a
disposable clone. Git bundles contain committed Git objects and refs only; they
do not include uncommitted work, Git LFS payloads, external package registries,
CI secrets, runner credentials, issues/PR metadata or service data.

## Mirror to the internal Git host

Set `IVHS_MIRROR_URL` using SSH or HTTPS and configure credentials through an
SSH key or Git credential helper. Never put a token or password in the URL.

First perform a dry run:

```sh
IVHS_MIRROR_URL='ssh://git@git.internal.example/Ivan-VHS/Reaper.git' \\
  python3 tools/ivhs_sovereign.py mirror
```

A write is intentionally guarded. Git's `--mirror` semantics make the
destination refs exactly match the source and can delete destination refs that
are absent from the source. Only mirror into a newly created/verified
destination, after reviewing the dry-run result:

```sh
IVHS_MIRROR_URL='ssh://git@git.internal.example/Ivan-VHS/Reaper.git' \\
  python3 tools/ivhs_sovereign.py mirror \\
    --apply \\
    --confirm-repository 'Ivan-VHS/Reaper' \\
    --allow-destination-deletions
```

Replace `Reaper` with this repository's exact name. The command refuses
the current origin host, a mismatched repository path, plaintext network
transport, embedded HTTP credentials, and unconfirmed mirror writes.

After migrating this repository to Forgejo, change `primary_host` in the
manifest to the internal Git hostname and keep `origin` pointing at that
canonical host. Treat GitHub as a read-only archival mirror, not as the
authoritative remote.

## Forgejo Actions integration

The workflow in `.forgejo/workflows/sovereign-readiness.yml` is the internal
Forgejo Actions counterpart to the GitHub validation workflow. The server must
enable Actions, and `DEFAULT_ACTIONS_URL` must point to the internal action
mirror. Mirror the pinned `actions/checkout` revision into the internal
`actions/checkout` repository before enabling this workflow.

Register runners at repository or organization scope, not globally. Use
ephemeral one-job runners on disposable VMs or containers, with pinned job
images and an internal dependency cache. Do not run untrusted pull-request
jobs on the Git host, on a persistent privileged host runner, or with release
secrets. Forgejo Runner executes repository-supplied code and must be treated
as a remote-code-execution boundary.

The Forgejo host deployment, runner registration and internal action mirror
are provisioned separately under `DAK/ops/sovereign-git`. This repository's
workflow is ready for that service; it does not claim that a server or runner
has already been deployed.


The destination hostname is pinned separately by `IVHS_MIRROR_HOST`. Set it
to exactly match the hostname in `IVHS_MIRROR_URL`; the mirror command refuses
a host mismatch and refuses plaintext or local-file transports.
