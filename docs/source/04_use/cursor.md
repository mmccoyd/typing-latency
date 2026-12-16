# Cursor blinking off

If your cursor blinks, you need to
set it to a non-blinking cursor when you run a test.
A blinking cursor isn't your friend when
trying to detect a typing-initiated brightness change.
With a decent
combination of ambient light and screen brightness and contrast,
all the non-blinking standard cursors
work well.
Though the block cursor █ provides the best contrast when that's needed.

Most apps have a preferences item to set a non-blinking cursor style.
Below are options for a few terminals and editors.

## Windows

Windows has a few terminals in use.

**Windows Terminal**:
The escape sequences work as they do elsewhere, including blinking,
but PowerShell has no `printf`.
Use `Write-Host` with the `` `e `` escape,
and under the PowerShell 5.1 that ships with Windows,
write `"$([char]27)[2 q"` instead.

```powershell
Write-Host -NoNewline "`e[6 q"  # bar         (for blink, use 5)
Write-Host -NoNewline "`e[4 q"  # underscore  (for blink, use 3)
Write-Host -NoNewline "`e[2 q"  # block       (for blink, use 1)
```

The cursor shape persists, but the blinking doesn't.
The shape is saved by: Settings > the profile > Appearance >
"Cursor shape",
or `"cursorShape": "filledBox"` in `settings.json`.
But there's no profile setting for blinking.
If you want to persist no blink in the terminal,
put the escape sequence in your PowerShell profile.
If you turn it off systemwide in Control Panel > Keyboard
by dragging "Cursor blink rate" all the way left, to "None",
that may also stop taskbar icons from flashing for notifications.

**Git Bash**, or any other mintty terminal:
The `printf` commands from the Linux section below work as written.
`CursorType=block` and `CursorBlinks=no` in `~/.minttyrc` make them the default.

**Legacy console window** (what `cmd.exe` opens by default):
Escape sequences only work if the running program enables them.
Right-click the title bar, choose Properties,
and pick a shape under the Terminal tab.
That setting attaches to the shortcut you opened the window from.

**WSL**:
The cursor belongs to whichever terminal hosts the session,
so use the Windows Terminal or mintty directions.

## macOS

In the macOS Terminal,
use `printf` to change to a solid cursor.
To restore a blinking cursor, use the corresponding odd value.

```sh
printf '\e[6 q'  # bar         (for blink, use 5)
printf '\e[4 q'  # underscore  (for blink, use 3)
printf '\e[2 q'  # block       (for blink, use 1)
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

## VS Code

Go to Settings and search for "editor cursor".
Under "Cursor Blinking", choose solid.

## Vim/Neovim

Use `:set guicursor=i:STYLE`.

```vim
:set guicursor=i:ver10
:set guicursor=i:hor10
:set guicursor=i:block
```

<!-- spellchecker:ignore fbcon mintty minttyrc -->
