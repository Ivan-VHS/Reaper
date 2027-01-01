# Native C Function Access core

This directory is the first native C11 access layer for the application/function inventory.

## Build

From the repository root:

\`cmake -S native/function_access -B build/function-access\`
\`cmake --build build/function-access --config Release\`
\`ctest --test-dir build/function-access --output-on-failure\`

## Use

\`build/function-access/function_access list\`
\`build/function-access/function_access search <text>\`
\`build/function-access/function_access show <id>\`
\`build/function-access/function_access check\`

On Windows, append \`.exe\` to the executable path.

The catalogue distinguishes functions already implemented in C, functions that
currently depend on a non-C host, partial implementations, planned work and
unsupported capabilities. A catalogue route is not an action handler: this
tool does not pretend to execute an operation until its C backend adapter is
actually connected and tested. It deliberately does not invoke a shell, load
unreviewed modules or silently cross process/platform boundaries.

This is a C-native discoverability and validation increment, not a claim that
the repository has been fully migrated to C. Existing non-C backend and GUI
components remain explicitly marked as such until their behavior is ported.
