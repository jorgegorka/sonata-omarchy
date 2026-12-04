# Sonata

Sonata for Omarchy. You write a request for your agents and keep it on the board.

Agents are not connected yet. A request waits on the board until one can take it.

![Sonata, with two made-up requests on the board](screenshot.png)

## Run it

1. Open a terminal in this folder.
2. Run `bin/build`.
3. Run `build/sonata`.

The board is saved in `~/.local/share/sonata-omarchy/board.json`. That folder is separate from the Sonata you already use, so this window does not read or change it.

## Shortcuts

Leave the request first with Esc when you want a key other than Ctrl+Enter. Space has to type a space inside a request, so it is not the send key.

| Key | Action |
| --- | --- |
| Space | New request |
| Ctrl+Enter | Send |
| Down / Up | Choose a request |
| D | Mark done |
| ? | Show or hide shortcuts |
| Esc | Close |
| Q | Quit |

Q asks before it throws away a request you have not sent.

## Install

Do not install this package yet. The machine already has a Sonata package, and both would want the name `sonata`. Run `build/sonata` until this window is the one you want in the launcher.
