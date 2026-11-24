// nk-land.cart.js — sprites for the land generator bench (nk-land.c)
// The world itself is drawn procedurally (cells, glyphs); these sprites are CHROME: one 16x16 pixel icon
// per land kind in the top bar, slot == the cart's bkind:
//   0 stolp farm · 1 polder · 2 pig farm · 3 slaughterhouse · 4 volkstuinen · 5 kassen · 6 camping · 7 park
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

// 1: a polder: the dike across the top, the water behind it, a windmill on the crown, ditches in the green below
function icon_polder() {
  const g = blank()
  rectfill(g, 0, 0, 15, 3, 12)                 // the boezem
  rectfill(g, 0, 4, 15, 5, 4)                  // the dike
  rectfill(g, 0, 6, 15, 15, 11)                // the polder
  for (const y of [9, 13]) line(g, 0, y, 15, y, 28)   // sloten
  line(g, 7, 6, 7, 15, 12); line(g, 8, 6, 8, 15, 12)  // the tocht
  rectfill(g, 11, 1, 12, 4, 5)                 // the mill's body
  line(g, 9, 0, 14, 3, 7); line(g, 14, 0, 9, 3, 7)    // its sails
  return flat(outlined(g))
}

// 2: a pig farm: long low sheds with grey roofs side by side, the silos at their feet, a pink pig in front
function icon_pigfarm() {
  const g = blank()
  rectfill(g, 0, 13, 15, 15, 15)               // the sand
  for (const x of [0, 5, 10]) { rectfill(g, x, 3, x + 4, 11, 6); line(g, x + 2, 3, x + 2, 11, 5) }   // three sheds, the ridge
  rectfill(g, 4, 9, 4, 12, 7); rectfill(g, 9, 9, 9, 12, 7)   // silos
  rectfill(g, 11, 12, 14, 14, 14); pixel(g, 14, 12, 8); pixel(g, 11, 14, 2); pixel(g, 14, 14, 2)   // a pig
  return flat(outlined(g))
}

// 3: a slaughterhouse: one long flat grey hall, the hook rail across it with carcasses hanging, a truck at the end
function icon_slaughter() {
  const g = blank()
  rectfill(g, 0, 13, 15, 15, 15)               // the yard
  rectfill(g, 1, 4, 14, 12, 6)                 // the hall
  line(g, 1, 4, 14, 4, 5)                      // the flat roof's edge
  line(g, 2, 6, 13, 6, 7)                      // the hook rail
  for (const x of [4, 8, 12]) { rectfill(g, x - 1, 7, x, 10, 14); pixel(g, x, 7, 8) }   // carcasses on the rail
  rectfill(g, 0, 11, 3, 13, 9)                 // the livestock truck
  return flat(outlined(g))
}

// 4: volkstuinen: four little gardens between fences, a shed in each, beds in rows, the path between
function icon_volk() {
  const g = blank()
  rectfill(g, 0, 0, 15, 15, 11)                // the gardens
  rectfill(g, 0, 7, 15, 8, 15)                 // the path
  line(g, 7, 0, 7, 6, 4); line(g, 7, 9, 7, 15, 4)   // the fences between
  for (const [x, y] of [[1, 1], [9, 1], [1, 12], [9, 12]]) { rectfill(g, x, y, x + 2, y + 2, 4); pixel(g, x + 1, y, 8) }   // sheds, red roofs
  for (const y of [2, 4, 11, 13]) { line(g, 4, y, 6, y, 3); line(g, 12, y, 14, y, 3) }   // the beds
  return flat(outlined(g))
}

// 5: kassen: the glasshouse's ridged glass roof, catching the light, rows of green inside, the basin beside it
function icon_kassen() {
  const g = blank()
  rectfill(g, 0, 12, 15, 15, 15)               // the sand
  rectfill(g, 0, 4, 12, 13, 12)                // the glass
  for (const x of [0, 3, 6, 9]) { line(g, x, 4, x + 1, 2, 7); line(g, x + 2, 2, x + 3, 4, 7) }   // the ridges (Venlo)
  for (const x of [1, 4, 7, 10]) line(g, x, 6, x, 12, 11)    // the crop rows
  pixel(g, 4, 8, 8); pixel(g, 7, 10, 8); pixel(g, 10, 7, 8)  // tomatoes
  rectfill(g, 13, 9, 15, 13, 1)                // the basin
  return flat(outlined(g))
}

// 6: a camping — a little orange tent and a white caravan on the grass under a blue sky
function icon_camping() {
  const g = blank()
  rectfill(g, 0, 11, 15, 14, 3)                // the grass
  trifill(g, 1, 11, 7, 11, 4, 5, 9)            // the tent
  line(g, 4, 6, 4, 11, 25); pixel(g, 4, 10, 0); pixel(g, 4, 9, 0)   // its door flap
  rectfill(g, 8, 6, 14, 10, 7)                 // the caravan
  rectfill(g, 9, 7, 10, 8, 12); rectfill(g, 12, 7, 13, 9, 22)       // its window, its door
  line(g, 8, 10, 14, 10, 6); pixel(g, 10, 11, 5); pixel(g, 7, 9, 5) // skirt, wheel, tow bar
  return flat(outlined(g))
}

// 7: a park — seen from above: lawns inside the fence, the gravel ring path, a pond with its footbridge,
//     trees, the tea house's red roof
function icon_park() {
  const g = blank()
  rectfill(g, 0, 0, 15, 15, 11)                // the lawn
  line(g, 1, 1, 14, 1, 15); line(g, 1, 14, 14, 14, 15); line(g, 1, 1, 1, 14, 15); line(g, 14, 1, 14, 14, 15)   // the ring path (gravel)
  rectfill(g, 4, 3, 11, 8, 12); pixel(g, 4, 3, 11); pixel(g, 11, 3, 11); pixel(g, 4, 8, 11); pixel(g, 11, 8, 11)   // the pond
  line(g, 7, 2, 7, 13, 15)                     // the central path, its bridge
  pixel(g, 6, 5, 4); pixel(g, 8, 5, 4)         // the bridge's railings
  rectfill(g, 9, 10, 12, 12, 8)                // the tea house
  pixel(g, 3, 11, 3); pixel(g, 2, 10, 3); pixel(g, 3, 10, 3); pixel(g, 13, 4, 3); pixel(g, 12, 4, 3); pixel(g, 2, 5, 3)   // trees
  pixel(g, 5, 11, 10)                          // the playground's sand
  return flat(outlined(g))
}

module.exports = {
  screenW: 480, screenH: 300, scale: 3,
  cellW: 16, cellH: 16,
  sprites: { 0: icon_stolp(), 1: icon_polder(), 2: icon_pigfarm(), 3: icon_slaughter(), 4: icon_volk(), 5: icon_kassen(), 6: icon_camping(), 7: icon_park() },
}
