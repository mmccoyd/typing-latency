" Vim config: Beyond the most core needs

" Features are grouped into core, nice, and slow.
" Within those, in-buffer features are listed before beyond-the-buffer.
" Comment prefixes mean: (nv) NeoVim-default, (sl) slower features.

" == If running Vi (Vim and Neovim already set) ==

set backspace=indent,eol,start  "nv: backspace over everything in insert mode


" == Slow machines ==

" If on slow machine, disable stuff
if $VIM_SLOW != ''
    " Disable syntax and filetype
    " Disabled already if did -u --noplugin but do with just vim foo
    syntax off     " as slows editing way down on old machines.
    filetype off

    " Load netrw, as we likely skipped plugin loads.
    " It is slow to load, but we often want it...
    runtime plugin/netrwPlugin.vim

    " On a slow machine, startup is faster when called as
    " vim -N -u ~/.vim/vimrc --noplugin

    finish  " Skip rest of file
endif


" == Nice ==

set scrolloff=0            "nv: allow cursor on very top/bottom lines

set ruler                  "nv sl: show the cursor position all the time
set showcmd                "nv sl: display incomplete commands

set number                 " Show line number of all lines, or current line
set relativenumber         "sl? Show all line numbers relative to current line

" Beyond buffer
set wildmenu               "nv sl?: display completion matches in status line
set path+=**               " Recursive `:find <file>` and gives tab completion
set shortmess+=I           " skip startup message

set nomodeline             " don't run commands from files we edit
set modelines=0            " number of mode lines to (not) read


" == Core ==

syntax enable              "nv sl:
filetype plugin indent on  "nv sl: load ft options.

silent! colorscheme retrobox " loading takes ~2 ms.

" Diff the buffer with the file on disk. Handy to resolve lingering swap files
if !exists(":DiffOrig")
  command DiffOrig vert new | set bt=nofile | r ++edit # | 0d_ | diffthis
                  \ | wincmd p | diffthis
endif

" Load optional packages (of plugins from pack/*/opt/, that come with Vim)
packadd comment     " gc to toggle commenting
packadd matchit     " Better % matching

