# Forest-City.dmg as one sees it: for dmgbuild (MIT licence), called by scripts/package-mac.sh. Picture behind it: tools/setup_art.py.
import os
here = os.path.dirname(os.path.abspath(defines["settings"]))
pack = defines["pack"]
format = "UDZO"
compression_level = 9
files = [os.path.join(pack, "Forest City.app"), os.path.join(pack, "READ ME FIRST.txt")]
symlinks = {"Applications": "/Applications"}
background = os.path.join(here, "dmg.png")  # dmg@2x.png beside it is found by itself
window_rect = ((200, 200), (720, 568))  # with the bar on top
default_view = "icon-view"
show_status_bar = show_tab_view = show_toolbar = show_pathbar = show_sidebar = False
icon_size = 104
text_size = 13
icon_locations = {"Forest City.app": (200, 145), "Applications": (520, 145), "READ ME FIRST.txt": (360, 432)}
