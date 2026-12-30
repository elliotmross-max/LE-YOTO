import controls as c
from pathlib import Path
pages=[c.levels[o['level']] for o in c.root]
Path('le-yoto/web_ui.html').write_text(Path('panel.html').read_text().replace('/*CONTROL_DATA*/',c.dump([c.meta,pages])))
