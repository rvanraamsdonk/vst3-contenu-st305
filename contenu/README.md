# Contenu kit

Shared house design system (rules in DESIGN.md, code in ui/). The same kit is used by LyricsRadar, Protean, Scoundrel, Origin, Siel Orchestra, Kestrel, DS8 and StixMaster; copy changes to all of them. Product dot colours are one registry (`CONTENU_PRODUCT_DOTS` in `ui/Tokens.h`), kept identical in every repo.

`ui/Standalone.*` (2026-11-17): the standalone app's Audio and MIDI settings panel (`addMenuItems` puts it in the product's menu)
and its title bar (`standalone::Window`, a member of the editor). Does nothing in a host.
