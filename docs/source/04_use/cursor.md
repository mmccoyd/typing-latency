# Cursor blinking off

If your cursor blinks, you need to
set it to a non-blinking cursor when you run a test.
A blinking cursor isn't your friend when
trying to detect a typing initiated brightness change.
With a decent
combination of ambient light and screen brightness and contrast,
all the non-blinking standard cursors
work well.
Though the block cursor █ provides the best contrast, when that's needed.

Most applications have a preferences item to set a non-blinking cursor style.
Below are options for a few terminals and editors.


## macOS

In the macOS Terminal,
use `printf` to change to a solid cursor.
To restore to a blinking cursor, use the corresponding odd value.

```sh
printf '\e[6 q'  # bar         (blink: 5)
printf '\e[4 q'  # underscore  (blink: 3)
printf '\e[2 q'  # block       (blink: 1)
```

In the Vim or Neovim GUI applications,
use `:set guicursor=i:STYLE`

```vim
:set guicursor=i:ver10
:set guicursor=i:hor10
:set guicursor=i:block
```


## Linux

In a graphical terminal,
the standard `printf` commands should set the cursor.

```sh
printf '\e[6 q'  # bar
printf '\e[4 q'  # underscore
printf '\e[2 q'  # block
```

In the bare console, use `echo` to turn off the blink
and `printf` to choose the thickness from underscore
through full block.
Unfortunately, there's no bar option.
For more information, see
[Cursor Appearance in the Linux Console](https://linuxgazette.net/137/anonymous.html).

```sh
echo 0 | sudo tee /sys/class/graphics/fbcon/cursor_blink

printf '\e[?2c'  # underscore
printf '\e[?6c'  # block

printf '\e[?0c'  # default (underscore)
printf '\e[?1c'  # invisible
```

## VSCode

Go to Settings and in the search bar search for 'editor cursor'.
Under 'Cursor Blinking', choose solid.

<!-- spellchecker:ignore fbcon -->
