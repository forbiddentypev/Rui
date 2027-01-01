# Wryden Editor Architecture

The graphical Editor is a separate Qt 6 application target. It consumes
`Wryden::WrydenApplication` and does not instantiate or access chat, memory,
personality, permission, tool, skill or project storage directly.

## Responsibility split

- C++ owns application lifecycle, backend integration, Qt thread bridging, and
  collection exposure.
- QML owns layout, responsive desktop/mobile presentation, navigation, and visual
  interaction.
- Backend state remains owned by the existing Wryden systems.
- Qt models and signals are delivered through `WrydenEditorBridge`.

## Target

`WrydenEditor` is linked against `WrydenAgent` and Qt Quick modules. The CLI target
remains independent and uses the same application boundary.

## Visual source

The desktop and phone layouts are based on `Docs/Image/laptop.png` and
`Docs/Image/Phone.png`. The compass rose emblem is provided as a crisp vector
resource at `Code/Editor/Resources/WrydenEmblem.svg` paired with the soft radial
halo `Code/Editor/Resources/WrydenGlow.svg`.
