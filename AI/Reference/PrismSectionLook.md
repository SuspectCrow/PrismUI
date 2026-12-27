# PrismSectionLook

The design of a Prism Section: its background, the spacing around and between its parts and its texts. In a Blueprint made from Prism Section it styles the parts it knows by name (see Prism Section).

## Settings

- `Background: PrismInteractiveLook`: The background behind the title, description and content. While the section is the active one (the one being read in its Prism Scroll Box) it shows the Selected state's look; the other states are not used.
- `Padding: Margin`: Space between the background's edge and what is inside it.
- `PaddingTokens: PrismSideTokens`: A theme number token for each side of Padding. It comes before the number; a side with None keeps its number.
- `TitleTypography: Name = Heading.Small`: Text style of the title.
- `DescriptionTypography: Name = Body.Small`: Text style of the description.
- `DescriptionColor: PrismColor`
- `DescriptionSpacing: float = 4 [0..]`: Space between the title and the description.
- `ContentSpacing: float = 12 [0..]`: Space between the title (or description) and the content. None when the section shows no title or description.
- `Header: PrismInteractiveLook`: The ground of a Collapsible section's header, behind the title and the description: it is what is clicked and focused.
- `HeaderOutset: Margin`: How far the header's ground reaches past the texts, into the section's Padding. The texts stay where they are, in line with the content and with sections that do not close.
- `HeaderOutsetTokens: PrismSideTokens`: A theme number token for each side of Header Outset. It comes before the number; a side with None keeps its number.
- `ArrowSpacing: float = 8 [0..]`: Space between the texts and the arrow.
- `ExpandTransition: PrismTransition`: How the content opens and closes. 0 seconds jumps.
- `ToggleSound: Name = Sound.Toggle`: Played when the player opens or closes the section. None is silent.
