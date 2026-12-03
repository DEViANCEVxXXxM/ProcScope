# Contributing

Build the project from source and run the Linux mock tests before submitting a pull request. Windows testing is especially welcome: document OS version, CPU architecture, relevant hardware type, actual and expected behavior, and reproducible steps. Redact private data from screenshots.

Keep the application in x86-64 assembly, preserve the Microsoft x64 ABI and unwind metadata, and use documented Windows APIs where possible. No CRT, mandatory third-party runtimes, privileged drivers or network services. Keep telemetry independent from presentation; never substitute simulated numbers for missing live data. New providers should handle unavailable hardware, API failures, warm-up and counter resets. Preserve the modular renderer and high-contrast cyberbrutalist design.

For changes that touch telemetry, add regression tests. For UI changes, attach real screenshots if available. Contributions are intended to be under the repository's license.
