# PrismTextEffects

What is drawn besides the letters' colour: shadows under the text, and a material the letters are drawn with.

## Settings

- `Shadows: Array<PrismTextShadow>`: The text's shadows, the first on top (as in CSS and Figma): Drop and Long ones under the letters, Inner ones inside them. They copy the letters, not the material. A text whose list is empty has no shadow layer and costs nothing extra; to switch a shadow on at run time, keep an entry in the list with Visible off.
- `Material: MaterialInterface`: A User Interface material the letters are drawn with: a gradient (an instance of /PrismUI/Materials/M_PrismTextGradient), an image (M_PrismTextImage) or a material of your own. Slate multiplies it by the text's colour, so use white text to show its colours as they are. Empty: the text's colour alone. A text in the Gradient colour mode is drawn with its Text Gradient instead.
