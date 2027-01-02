# Menu artwork

The title and launcher icons use the supplied title screenshot. The smaller Freeplay and Options labels in assets/words.png use the supplied menu screenshot. The background in assets/paper.png and the other lettering in assets/words.png were prepared using built-in image generation with the supplied menu as reference. The PNGs supply the compact artwork compiler. The lettering is stored as word sprites, with coordinates in src/main.c.

## Background prompt

Edit target is the supplied yellow menu screenshot. Make a clean background plate for this calculator menu. Precisely preserve the yellow paper color, orange rough pencil lineart and framing, edge to edge, 16:9 landscape. Remove ALL black and white words, little icons, blue border, version numbers, fullscreen icon, and fill the holes with matching yellow and orange sketch lines, seamlessly continuing the pencil sketch behind. No text, no UI, no new elements, only the flat original sketch background.

## Selection and options lettering prompt

Use the uploaded screenshot as a typography reference ONLY. Create a new vertical sprite sheet of SIX individual menu words in a single centered column, isolated on pure flat white. Exactly match the selected story mode lettering, thick playful irregular dancing uppercase WHITE bubble letters with VERY HEAVY united BLACK outlines. Tight hand-drawn bouncy chunky, playful thick cartoon type. No shadows, no colors, no background illustration. All six have white interiors and heavy black outlines. Separate the six rows by abundant blank white space and don't clip any edges. Each phrase is one line. First line "FREEPLAY", second line "OPTIONS", third line "CONTROLS", fourth line "MOTION", fifth line "KEY LABELS", sixth line "RESET KEYS". No other text. Portrait format.

## Controls lettering prompt

Use the supplied menu screenshot as a typography reference only. Make a sprite sheet, pure white flat background. In a single column of eight separate centered lines, set the words below in thick, chunky, playful BLACK uppercase cartoon lettering like the black "FREEPLAY" lettering in the reference. Keep letters bold, readable, slightly tilted, with a bouncy baseline, tight tracking and small but clear space between letters. No outlines, no color, no shadow, no border, no extra marks or text. Portrait orientation, ample blank white space between every word. Each of these words goes on its own separate line in this exact order:
MENU
GAME
LEFT
DOWN
UP
RIGHT
ON
OFF

## Tutorial

The supplied Freeplay, loading and results screenshots provide free.png, load.png, results.png and the feedback labels. The uploaded silent Tutorial capture supplies the stage pose atlas and the health icons. The chart in src/tutorial.c follows the observed motion of the two sets of arrows on a 300 ms grid. No video player, external asset download, or audio file is required at runtime.

## Compact release

The title retains its full RGB565 colors. The other screens use indexed palettes. The Tutorial stage uses up to 64 palette entries, including the transparency key. The compiler reuses similar pixels from earlier poses before applying DEFLATE. The add-in expands the selected stage during loading. All poses and source dimensions are preserved. Small changes to colors and shading are expected.

