# Neovim on host

Some pointers to useful packages.
This isn't a full setup guide.

-   Bash Language Server (LSP)
    [GitHub](https://github.com/bash-lsp/bash-language-server).
    When `shellcheck` is on PATH, the language server runs it on
    every change and surfaces the findings as diagnostics — the
    same lint feedback the VS Code shellcheck extension provides.
    Inside the dev container, `shellcheck` is pre-installed; on
    the host, see `host_tools.md`.

-   `mfussenegger/nvim-lint` is an alternative that calls
    `shellcheck` directly without a language server, if you
    prefer not to run `bash-language-server`.

-   `shfmt` shell formatter — pair with `shellcheck` so format
    runs first and the lint output is signal, not style noise.
    Wire through `stevearc/conform.nvim`,
    `mhartington/formatter.nvim`,
    or an `efm-langserver` LSP entry.
    Run it without flags:
    it reads the project's settings from `.editorconfig`.

If also editing the `tl-codev` container,

-   `hadolint` Dockerfile linter — `mfussenegger/nvim-lint`
    has built-in `hadolint` support; configure it for the
    `dockerfile` filetype. Project suppressions live in
    the `tl-codev` repo's `.hadolint.yaml`.
