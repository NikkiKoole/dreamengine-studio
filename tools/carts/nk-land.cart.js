// nk-land.cart.js — sprites for the land generator bench (nk-land.c)
// The world itself is drawn procedurally (cells, glyphs); these sprites are CHROME: one 16x16 pixel icon
// per land kind in the top bar, slot == the cart's bkind:
//   0 stolp farm
// Transparent bg = index 0 (the colorkey); outlines use 16.
const { blank, pixel, rectfill, line, trifill, outlined, flat } = require('../sprite-draw.js')

// 0: a stolp farm: the great dark pyramid roof down almost to the ground, the brick front with two white
// windows and the door, the polder green round it, a ditch in front
function icon_stolp() {
  const g = blank()
  rectfill(g, 0, 11, 15, 15, 11)               // the pasture
  line(g, 0, 15, 15, 15, 12)                   // the ditch
  trifill(g, 8, 1, 0, 11, 15, 11, 5)           // the roof (thatch-dark)
  line(g, 8, 1, 8, 1, 4)
  rectfill(g, 4, 9, 11, 12, 4)                 // the brick front under the eaves
  pixel(g, 5, 10, 7); pixel(g, 10, 10, 7)      // windows
  rectfill(g, 7, 10, 8, 12, 20)                // the door
  pixel(g, 13, 13, 7); pixel(g, 14, 13, 7); pixel(g, 13, 12, 5)   // a cow
  return flat(outlined(g))
}

module.exports = {
  screenW: 480, screenH: 300, scale: 3,
  cellW: 16, cellH: 16,
  sprites: { 0: icon_stolp() },
}
