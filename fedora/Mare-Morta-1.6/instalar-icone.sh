#!/bin/sh
# Maré Morta | Autoria: calielfpinheiro12-sketch
set -eu
cd "$(dirname "$0")"
python3 - <<'PY'
import os,shutil
from pathlib import Path
data=Path(os.environ.get('XDG_DATA_HOME') or Path.home()/'.local/share').resolve()
game=data/'mare-morta'/'mare-morta'
icon=data/'icons/hicolor/512x512/apps/mare-morta.png'
entry=data/'applications/mare-morta.desktop'
for target in (game,icon,entry): target.parent.mkdir(parents=True,exist_ok=True)
shutil.copy2('mare-morta',game);game.chmod(0o755)
shutil.copyfile('mare-morta.png',icon)
path=str(game).replace('%','%%')
for ch in ('\\','"','$','`'):path=path.replace(ch,'\\'+ch)
path=path.replace('\\','\\\\')
entry.write_text('[Desktop Entry]\nType=Application\nName=Maré Morta\nComment=Jogo de calielfpinheiro12-sketch\nExec="'+path+'"\nIcon=mare-morta\nTerminal=false\nCategories=Game;ActionGame;\nStartupWMClass=mare-morta\n')
print('Maré Morta instalado no menu de aplicativos.')
PY
