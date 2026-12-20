[0.4.3]

Added

• Blendend.Image.from_data!/1 to decode an in-memory image binary directly and raise Blendend.Error on failure.

[0.4.2]

Added

• Blendend.Style.Color.alpha/1 and Blendend.Style.Color.alpha!/1 to read the alpha channel (0..255) of a color resource.
• Blendend.Style.Color.set_alpha/2 and Blendend.Style.Color.alpha/2 (backed by the color_set_alpha/2 NIF) to derive a new color resource with an updated alpha value while preserving RGB channels.
• Blendend.Draw.alpha/1 and Blendend.Draw.alpha/2 DSL helpers for adjusting color alpha directly inside draw blocks.

Fixed

• Corrected the @spec return type on Blendend.Style.Color.random/0 to t().
