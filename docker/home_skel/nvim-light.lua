-- Light Neovim: for $EDITOR / $VISUAL — git commits, sudoedit, Claude <Ctrl-G>.
-- No plugins, no LSP, fast start; the full config is deliberately not loaded.
-- Loaded via `nvim -u`, so the bundled runtime still loads: the gitcommit
-- ftplugin (textwidth=72, spell) handles commit messages with nothing added.

-- spellchecker:ignore shiftwidth expandtab softtabstop smartcase ignorecase
-- spellchecker:ignore splitbelow splitright relativenumber

local options = {

  -- In buffer

  -- Indent: four spaces, not tabs (Neovim otherwise defaults to 8-wide tabs)
  shiftwidth = 4, -- spaces used for each (auto)indent
  expandtab = true, -- inserting a <Tab> inserts spaces instead
  softtabstop = -1, -- # of spaces a <Tab> counts for. -1 = shiftwidth
  tabstop = 4, -- width of any literal tabs already in a file

  -- Search
  ignorecase = true, -- ignore case in searches
  smartcase = true, -- unless the pattern contains capitals

  -- Lines
  number = true,
  relativenumber = true,

  -- Beyond buffer

  splitbelow = true, -- open horizontal splits below
  splitright = true, -- open vertical splits to the right
  mouse = "a", -- mouse available in all modes
}

for k, v in pairs(options) do
  vim.opt[k] = v
end

-- clipboard left at Neovim's default ("") on purpose: syncing to the system
-- selection pops up on every delete under Wayland. Match the full config.

-- To match the vim config's colorscheme, uncomment:
-- vim.cmd.colorscheme("retrobox")
