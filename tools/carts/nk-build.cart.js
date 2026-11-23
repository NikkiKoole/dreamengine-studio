// config for nk-build.c — the building-kind toolbar icons, drawn with sprite-draw.js.
// The world itself is drawn procedurally (cells, glyphs); these sprites are CHROME: one 16x16
// pixel icon per building kind in the top bar, slot == the cart's bkind:
//   0 galerijflat · 1 street row · 2 supermarket · 3 portiekflat · 4 cafe · 5 factory · 6 atelier
//   7 camping · 8 night shelter · 9 prison · 10 station · 11 mall · 12 castle · 13 brutalist slab · 14 kommunalka · 15 dom-kommuna · 16 khrushchyovka · 17 microrayon · 18 factory-kitchen · 19 office block · 20 primary school · 21 GP practice · 22 hospital · 23 park · 24 night shop · 25 restaurant · 26 luxe restaurant · 27 brownstone · 28 villa · 29 police station · 30 koepel prison · 31 bar · 32 club · 33 coffeeshop · 34 public space · 35 casino   (bar order: 0 3 27 28 13 14 15 16 17 1 4 31 32 33 35 25 26 24 20 21 22 23 2 11 5 18 19 6 7 8 29 9 30 10 12 34; two rows of 18)
// Transparent bg = index 0 (the colorkey); outlines use 16.
// pico32 indices used: 4 brown · 5 dk-grey · 6 lt-grey · 7 white · 8 red · 9 orange · 10 yellow
// · 11 green · 12 blue · 13 indigo · 20 dk-brown · 22 med-grey · 23 lt-yellow · 24 dk-red · 28 true blue.
// Iterate: node tools/sprite-preview.js nk-build   (then Read the PNG).

const { blank, pixel, rectfill, line, trifill, circlefill, outlined, flat } = require('../sprite-draw.js')

// 0: a galerijflat — a long concrete slab, gallery bands across it, lit kitchen windows,
//    the stair/lift tower sticking up at one end
function icon_galerij() {
  const g = blank()
  rectfill(g, 4, 4, 14, 14, 6)                 // the slab
  rectfill(g, 1, 2, 4, 14, 22)                 // the tower, taller
  rectfill(g, 2, 3, 3, 3, 13)                  // lift machine room light
  for (const y of [6, 9, 12]) line(g, 4, y, 14, y, 5)          // gallery floor bands
  for (const y of [5, 8, 11]) for (let x = 5; x <= 13; x += 2) pixel(g, x, y, (x * 7 + y) % 3 ? 23 : 10)   // windows, some lit
  line(g, 2, 5, 2, 13, 12)                     // glazed stairwell
  rectfill(g, 4, 13, 14, 14, 13)               // plinth: storage doors
  for (let x = 5; x <= 13; x += 2) pixel(g, x, 14, 5)
  return flat(outlined(g))
}

// 1: a street row — three narrow Dutch gabled houses, the right one a shop with a striped awning
function icon_row() {
  const g = blank()
  const houses = [[0, 4, 4], [5, 9, 24], [10, 14, 20]]        // x0, x1, brick colour
  for (const [a, b, c] of houses) {
    rectfill(g, a, 7, b, 14, c)                               // the front
    trifill(g, a, 7, b, 7, (a + b) >> 1, 3, c)                // the gable
    pixel(g, (a + b) >> 1, 5, 23)                             // attic window
  }
  for (const [a] of houses.slice(0, 2)) { rectfill(g, a + 1, 8, a + 3, 9, 12); rectfill(g, a + 1, 11, a + 1, 14, 20) }   // windows + doors
  rectfill(g, 2, 12, 3, 13, 12); rectfill(g, 7, 12, 8, 13, 12)
  for (let x = 10; x <= 14; x++) { pixel(g, x, 9, x % 2 ? 8 : 7); pixel(g, x, 10, x % 2 ? 8 : 7) }   // shop awning
  rectfill(g, 11, 11, 14, 14, 12)                             // shop window
  pixel(g, 10, 12, 9); pixel(g, 10, 13, 9)                    // a crate of oranges outside
  return flat(outlined(g))
}

// 2: a supermarket — a wide low hall, a red sign band, a glass front with a door, a cart outside
function icon_market() {
  const g = blank()
  rectfill(g, 0, 6, 15, 13, 6)                 // the hall
  rectfill(g, 0, 4, 15, 6, 8)                  // sign band
  for (let x = 2; x <= 13; x += 2) pixel(g, x, 5, 10)        // the name, in yellow dots
  rectfill(g, 1, 8, 14, 12, 12)                // glass front
  for (let x = 3; x <= 13; x += 3) line(g, x, 8, x, 12, 28)  // window mullions
  rectfill(g, 10, 9, 11, 12, 7)                // the doors
  // a shopping cart in front
  line(g, 1, 11, 6, 11, 7); line(g, 2, 12, 5, 12, 7); line(g, 1, 11, 2, 13, 7)
  pixel(g, 2, 14, 16); pixel(g, 5, 14, 16); line(g, 6, 11, 7, 10, 7)
  line(g, 0, 14, 15, 14, 5)                    // pavement
  return flat(outlined(g))
}

// 3: a portiekflat — a 4-storey brick block, the stair bay down the middle with its tall stair
//    windows lit, flats either side, the shared street door at the bottom of the bay
function icon_portiek() {
  const g = blank()
  rectfill(g, 1, 3, 14, 14, 4)                 // brick
  rectfill(g, 6, 2, 9, 14, 20)                 // the stair bay, a little proud of the facade
  for (const y of [4, 7, 10]) {
    rectfill(g, 2, y, 4, y + 1, 12); rectfill(g, 11, y, 13, y + 1, 12)   // flat windows
    pixel(g, 3, y, (y % 2) ? 23 : 12); pixel(g, 12, y + 1, (y % 2) ? 12 : 23)
  }
  for (const y of [3, 6, 9]) rectfill(g, 7, y, 8, y + 1, 10)            // stair windows, lit
  rectfill(g, 7, 12, 8, 14, 13)                // the street door
  line(g, 1, 13, 5, 13, 22); line(g, 10, 13, 14, 13, 22)               // ground-floor sills
  return flat(outlined(g))
}

// 4: a cafe — a brown corner cafe, striped awning, a warm window, a terrace table with two chairs
function icon_cafe() {
  const g = blank()
  rectfill(g, 1, 4, 14, 14, 20)                // dark brown front
  rectfill(g, 1, 2, 14, 4, 24)                 // the cornice, dark red
  for (let x = 2; x <= 13; x += 3) pixel(g, x, 3, 10)        // the name, in lights
  for (let x = 1; x <= 14; x++) { pixel(g, x, 5, x % 2 ? 8 : 7); pixel(g, x, 6, x % 2 ? 8 : 7) }   // awning
  rectfill(g, 2, 8, 8, 11, 9); rectfill(g, 3, 9, 7, 10, 10)  // the warm window
  rectfill(g, 10, 8, 12, 14, 4); pixel(g, 11, 11, 10)        // the door
  // terrace: a little table and two chairs on the pavement
  line(g, 2, 13, 6, 13, 7); pixel(g, 4, 14, 7); pixel(g, 1, 14, 22); pixel(g, 7, 14, 22)
  line(g, 0, 15, 15, 15, 5)
  return flat(outlined(g))
}

// 5: a factory — a sawtooth roof of north lights, a tall chimney with a puff of smoke, a loading door
function icon_factory() {
  const g = blank()
  rectfill(g, 1, 8, 14, 14, 22)                // the hall
  for (let i = 0; i < 4; i++) trifill(g, 1 + i * 3, 8, 4 + i * 3, 8, 4 + i * 3, 5, 6)   // sawtooth roof
  for (let i = 0; i < 4; i++) line(g, 4 + i * 3, 5, 4 + i * 3, 8, 12)                  // the north lights
  rectfill(g, 12, 1, 13, 8, 24)                // the chimney
  pixel(g, 13, 0, 6); pixel(g, 14, 0, 7); pixel(g, 15, 1, 6)                        // smoke
  rectfill(g, 3, 10, 7, 14, 5); line(g, 3, 11, 7, 11, 22); line(g, 3, 13, 7, 13, 22)  // roller door
  rectfill(g, 10, 10, 12, 11, 10)              // a lit window
  line(g, 0, 15, 15, 15, 5)
  return flat(outlined(g))
}

// 6: a garment atelier — a dim room, a row of sewing machines, a bare bulb hanging from its wire
function icon_atelier() {
  const g = blank()
  rectfill(g, 0, 2, 15, 14, 20)                // the room, dark brown
  line(g, 8, 2, 8, 4, 5); rectfill(g, 7, 5, 9, 6, 10); pixel(g, 8, 7, 23)   // wire, bulb, glow
  for (const x of [1, 6, 11]) {                // three machines on a long table
    rectfill(g, x, 10, x + 3, 10, 7)           // the machine's arm
    rectfill(g, x, 11, x, 12, 7); pixel(g, x + 3, 11, 7)
    pixel(g, x + 2, 9, 8)                      // a spool of red thread
  }
  line(g, 0, 13, 15, 13, 4)                    // the table
  line(g, 0, 15, 15, 15, 5)
  return flat(outlined(g))
}

// 7: a camping — a little orange tent and a white caravan on the grass under a blue sky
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

// 8: a night shelter — a brick building at night, a lit doorway, a little bed on the sign, a moon
function icon_shelter() {
  const g = blank()
  rectfill(g, 0, 0, 15, 15, 17)                // night sky (darker blue)
  pixel(g, 13, 2, 10); pixel(g, 12, 1, 10); pixel(g, 12, 2, 23); pixel(g, 2, 3, 7)   // a crescent moon, a star
  rectfill(g, 2, 5, 13, 14, 4)                 // the building
  rectfill(g, 4, 6, 11, 8, 20)                 // the sign board
  rectfill(g, 5, 7, 10, 7, 7); pixel(g, 5, 6, 7)   // a bed on it: mattress + headboard
  rectfill(g, 6, 10, 9, 14, 10); rectfill(g, 7, 11, 8, 14, 23)   // the lit doorway
  pixel(g, 3, 10, 12); pixel(g, 12, 10, 12)    // two windows
  line(g, 0, 15, 15, 15, 5)
  return flat(outlined(g))
}

// 9: a prison — a high grey wall, a watchtower with its lamp, a barred window, razor wire on top
function icon_prison() {
  const g = blank()
  rectfill(g, 0, 7, 15, 14, 22)                // the wall
  for (let x = 0; x <= 15; x += 2) pixel(g, x, 6, 6)          // razor wire
  rectfill(g, 11, 1, 14, 14, 5)                // the watchtower
  rectfill(g, 10, 1, 15, 2, 21); pixel(g, 12, 3, 10); pixel(g, 13, 3, 23)   // its roof and lamp
  rectfill(g, 3, 9, 7, 12, 17)                 // a window, dark inside
  for (const x of [4, 6]) line(g, x, 9, x, 12, 6)             // its bars
  line(g, 0, 15, 15, 15, 5)
  return flat(outlined(g))
}

// 10: a station — a brick front with a big clock, a yellow train pulling in underneath
function icon_station() {
  const g = blank()
  rectfill(g, 1, 3, 14, 9, 4)                  // the station front
  trifill(g, 1, 3, 14, 3, 8, 0, 24)            // its gable
  circlefill(g, 8, 5, 2, 7); pixel(g, 8, 4, 0); pixel(g, 9, 5, 0)   // the clock and its hands
  rectfill(g, 3, 7, 4, 9, 12); rectfill(g, 12, 7, 13, 9, 12)        // windows
  rectfill(g, 0, 10, 15, 13, 10)               // the train, NS yellow
  for (let x = 1; x <= 13; x += 3) rectfill(g, x, 11, x + 1, 11, 28) // its windows
  line(g, 0, 14, 15, 14, 5); pixel(g, 3, 14, 6); pixel(g, 11, 14, 6) // rails, wheels
  return flat(outlined(g))
}

// 11: a shopping mall — a long two-storey block, a glass atrium roof over the entrance, shop
//     windows on both floors, a banner, the glass doors
function icon_mall() {
  const g = blank()
  rectfill(g, 0, 5, 15, 14, 6)                 // the block
  trifill(g, 4, 5, 11, 5, 8, 1, 28)            // the glass atrium roof
  line(g, 8, 2, 8, 4, 12); line(g, 6, 4, 10, 4, 12)
  rectfill(g, 0, 5, 15, 5, 22)                 // the roof edge
  for (let x = 1; x <= 13; x += 4) { rectfill(g, x, 7, x + 2, 8, 12); rectfill(g, x, 11, x + 2, 12, 12) }   // shop windows, two floors
  for (let x = 1; x <= 13; x += 4) pixel(g, x + 1, 7, [8, 10, 11, 9][(x >> 2) & 3])                     // a lit sign in each
  rectfill(g, 6, 9, 9, 9, 8)                   // the banner
  rectfill(g, 6, 11, 9, 14, 13)                // the glass doors
  line(g, 7, 11, 7, 14, 7); line(g, 8, 11, 8, 14, 7)
  line(g, 0, 14, 5, 14, 5); line(g, 10, 14, 15, 14, 5)
  return flat(outlined(g))
}

// 12: a castle — a brick curtain wall between two round-ish towers with battlements, a gate with a
//     dark arch, the moat in front
function icon_castle() {
  const g = blank()
  rectfill(g, 0, 13, 15, 14, 28)               // the moat
  pixel(g, 3, 13, 12); pixel(g, 11, 14, 12)
  rectfill(g, 3, 6, 12, 12, 4)                 // the curtain
  for (let x = 3; x <= 12; x += 2) pixel(g, x, 5, 4)          // merlons
  for (const tx of [0, 12]) {                  // two towers
    rectfill(g, tx, 3, tx + 3, 12, 20)
    pixel(g, tx, 2, 20); pixel(g, tx + 2, 2, 20)
    pixel(g, tx + 1, 6, 0); pixel(g, tx + 1, 7, 0)            // an arrow slit
  }
  rectfill(g, 6, 9, 9, 12, 0)                  // the gate
  pixel(g, 7, 8, 0); pixel(g, 8, 8, 0)
  line(g, 6, 10, 9, 10, 5); line(g, 6, 12, 9, 12, 5)         // the portcullis
  rectfill(g, 7, 13, 8, 14, 4)                 // the bridge
  line(g, 13, 0, 13, 2, 7); rectfill(g, 14, 0, 15, 1, 8)     // a flag
  return flat(outlined(g))
}

// 13: a brutalist slab (an Unité d'Habitation) — a grey concrete block on pilotis, a grid of deep
//     loggias with the odd coloured side wall, the shopping street's band of glass, a roof structure
function icon_unite() {
  const g = blank()
  rectfill(g, 1, 3, 14, 11, 22)                // the slab
  for (let y = 4; y <= 10; y += 2) for (let x = 2; x <= 13; x += 2) pixel(g, x, y, 5)   // the loggias' deep shadows
  for (const [x, y, c] of [[2, 4, 8], [6, 6, 10], [10, 4, 12], [12, 8, 11], [4, 10, 9], [8, 10, 8]]) pixel(g, x, y, c)   // coloured side walls
  line(g, 1, 7, 14, 7, 28)                     // the shopping street: a band of glass
  for (const x of [2, 5, 8, 11, 14]) line(g, x, 12, x, 14, 6)   // pilotis
  rectfill(g, 4, 1, 7, 2, 6); pixel(g, 11, 2, 6); pixel(g, 12, 1, 6)   // roof structures
  line(g, 0, 14, 15, 14, 5)
  return flat(outlined(g))
}

// 14: a kommunalka — a tall pre-revolution apartment house, ochre stucco, tall windows (a few lit,
//     a few curtained in different colours: different families), the grand front door, a stove pipe
function icon_kommunalka() {
  const g = blank()
  rectfill(g, 2, 2, 13, 14, 9)                 // the stucco front (ochre)
  rectfill(g, 2, 1, 13, 1, 4)                  // the cornice
  for (let y = 3; y <= 11; y += 3) for (let x = 3; x <= 12; x += 3) rectfill(g, x, y, x + 1, y + 1, 12)   // tall windows
  for (const [x, y, c] of [[3, 3, 10], [9, 6, 8], [6, 9, 11], [12, 3, 23], [3, 9, 10], [12, 9, 13]]) pixel(g, x, y, c)   // lights and curtains: many families
  rectfill(g, 7, 12, 8, 14, 20); pixel(g, 7, 11, 4); pixel(g, 8, 11, 4)   // the paradnaya's door
  line(g, 11, 0, 11, 1, 5)                     // a stove pipe
  return flat(outlined(g))
}

// 15: a dom-kommuna (Narkomfin) — a white constructivist slab on pilotis with ribbon windows, the
//     low communal block beside it with a big glass wall, the bridge between, a red accent
function icon_narkomfin() {
  const g = blank()
  rectfill(g, 5, 2, 15, 9, 7)                  // the slab, white
  for (const y of [3, 5, 7]) line(g, 6, y, 15, y, 28)   // ribbon windows
  for (const x of [6, 9, 12, 15]) line(g, x, 10, x, 13, 6)   // pilotis
  rectfill(g, 0, 7, 3, 13, 6)                  // the communal block
  rectfill(g, 0, 8, 2, 12, 12)                 // its glass wall
  line(g, 3, 6, 5, 6, 22)                      // the bridge
  rectfill(g, 13, 0, 15, 1, 8)                 // a red roof pavilion
  line(g, 0, 14, 15, 14, 5)
  return flat(outlined(g))
}

// 16: a khrushchyovka — a pale five-storey panel block, the panel joints in a grid, small windows,
//     two section entrances with little canopies
function icon_khrushch() {
  const g = blank()
  rectfill(g, 0, 3, 15, 14, 6)                 // the block (pale panels)
  for (let x = 0; x <= 15; x += 3) line(g, x, 3, x, 14, 22)   // the panel joints
  for (let y = 5; y <= 13; y += 2) line(g, 0, y, 15, y, 22)
  for (let y = 4; y <= 12; y += 2) for (let x = 1; x <= 14; x += 3) pixel(g, x, y, (x * 3 + y) % 5 ? 12 : 10)   // windows, a few lit
  for (const x of [4, 11]) { rectfill(g, x, 12, x + 1, 14, 20); line(g, x - 1, 11, x + 2, 11, 5) }   // entrances + canopies
  line(g, 0, 3, 15, 3, 5)                      // the flat roof
  return flat(outlined(g))
}

// 17: a microrayon — seen from above: three panel blocks round a green courtyard, the kindergarten
//     with its orange roof in the middle, a sandpit, a tree
function icon_microrayon() {
  const g = blank()
  rectfill(g, 0, 0, 15, 15, 11)                // the courtyard's grass
  rectfill(g, 2, 0, 15, 2, 6); rectfill(g, 2, 13, 13, 15, 6); rectfill(g, 0, 2, 2, 12, 6)   // the blocks
  for (let x = 3; x <= 14; x += 3) { pixel(g, x, 1, 22); pixel(g, x, 14, 22) } for (let y = 4; y <= 11; y += 3) pixel(g, 1, y, 22)
  rectfill(g, 6, 6, 10, 9, 9)                  // the kindergarten's roof
  rectfill(g, 12, 5, 13, 6, 10)                // a sandpit
  pixel(g, 4, 10, 3); pixel(g, 4, 9, 3); pixel(g, 5, 10, 3)   // a tree
  line(g, 3, 12, 14, 12, 5)                    // the path
  return flat(outlined(g))
}

// 18: a factory-kitchen — a long constructivist block with a ribbon window, a chimney with steam,
//     and the soup pot on its front
function icon_fkitchen() {
  const g = blank()
  rectfill(g, 1, 6, 14, 15, 6)                 // the block (grey concrete)
  line(g, 1, 6, 14, 6, 5)                      // the flat roof
  rectfill(g, 2, 8, 13, 9, 12)                 // the canteen's ribbon window
  rectfill(g, 11, 1, 12, 5, 4)                 // the chimney (brick)
  pixel(g, 10, 0, 7); pixel(g, 12, 0, 7); pixel(g, 9, 1, 6)   // steam
  rectfill(g, 4, 11, 9, 14, 5)                 // the pot
  line(g, 3, 11, 10, 11, 0)                    // its rim
  pixel(g, 5, 10, 7); pixel(g, 7, 9, 7); pixel(g, 8, 10, 7)   // steam off the soup
  rectfill(g, 11, 12, 12, 15, 9)               // the dispatch door
  return flat(outlined(g))
}

// 19: an office block after the Groot Handelsgebouw — a long concrete block with ribbon windows, the
//     canteen pavilion on the roof, the porter's entrance, a lorry driving into the passage
function icon_office() {
  const g = blank()
  rectfill(g, 0, 5, 15, 14, 6)                 // the block (concrete)
  for (let y = 6; y <= 12; y += 2) line(g, 0, y, 15, y, 12)   // ribbon windows
  for (let x = 2; x <= 14; x += 3) line(g, x, 6, x, 12, 5)    // the concrete frame
  rectfill(g, 5, 3, 10, 4, 6); line(g, 5, 2, 10, 2, 5)        // the roof pavilion
  line(g, 0, 5, 15, 5, 5)                      // the roof's edge
  rectfill(g, 7, 13, 8, 14, 20)                // the entrance
  rectfill(g, 1, 12, 3, 14, 20)                // the passage into the court
  rectfill(g, 0, 13, 1, 14, 8); pixel(g, 1, 12, 8)   // a lorry nosing in
  return flat(outlined(g))
}

// 20: a primary school — a low brick school with big classroom windows, the clock in its gable, the
//     front door, a fenced playground with a slide
function icon_school() {
  const g = blank()
  rectfill(g, 1, 5, 14, 12, 4)                 // the brick school
  line(g, 0, 5, 15, 5, 5)                      // the flat roof's edge
  for (let x = 5; x <= 10; x++) line(g, x, 5 - Math.min(x - 5, 10 - x), x, 5, 4)   // the gable
  pixel(g, 7, 4, 7); pixel(g, 8, 4, 7)         // the clock
  rectfill(g, 2, 7, 5, 10, 12); rectfill(g, 10, 7, 13, 10, 12)   // the classroom windows
  line(g, 2, 8, 5, 8, 6); line(g, 10, 8, 13, 8, 6)               // their transoms
  rectfill(g, 7, 9, 8, 12, 20)                 // the front door
  rectfill(g, 0, 13, 15, 15, 6)                // the playground
  for (let x = 0; x <= 15; x += 2) pixel(g, x, 13, 5)            // the fence
  line(g, 11, 14, 13, 12, 8); pixel(g, 13, 13, 8)                // a slide
  pixel(g, 4, 14, 10)                          // a ball
  return flat(outlined(g))
}

// 21: a GP practice — a low brick practice with the doctors' nameplate, and the pharmacy next door
//     under its green cross
function icon_gp() {
  const g = blank()
  rectfill(g, 0, 6, 15, 14, 4)                 // the building
  line(g, 0, 6, 15, 6, 5)                      // the flat roof
  line(g, 10, 6, 10, 14, 5)                    // the party wall: the pharmacy on the right
  rectfill(g, 1, 8, 3, 10, 12); rectfill(g, 6, 8, 8, 10, 12)   // the waiting room's windows
  rectfill(g, 4, 11, 5, 14, 20)                // the practice's door
  rectfill(g, 1, 12, 2, 12, 7)                 // the nameplate
  rectfill(g, 11, 9, 14, 11, 12); rectfill(g, 13, 12, 14, 14, 20)   // the pharmacy's shop window, its door
  rectfill(g, 12, 2, 14, 4, 11); line(g, 13, 1, 13, 5, 11); line(g, 11, 3, 15, 3, 11)   // the green cross
  pixel(g, 13, 3, 7)
  return flat(outlined(g))
}

// 22: a hospital — a pale slab of ward floors with ribbon windows, the red cross on top, the low base with
//     its entrance, an ambulance at the emergency door
function icon_hospital() {
  const g = blank()
  rectfill(g, 2, 3, 13, 13, 7)                 // the slab (white)
  for (let y = 5; y <= 11; y += 2) line(g, 3, y, 12, y, 12)   // ward windows
  rectfill(g, 0, 11, 15, 14, 6)                // the low base
  line(g, 0, 11, 15, 11, 5)
  rectfill(g, 6, 12, 8, 14, 12)                // the entrance
  rectfill(g, 6, 0, 8, 2, 8); line(g, 5, 1, 9, 1, 8); pixel(g, 7, 1, 7)   // the red cross
  rectfill(g, 11, 13, 15, 15, 7); line(g, 11, 13, 15, 13, 8); pixel(g, 12, 15, 5); pixel(g, 14, 15, 5)   // the ambulance
  return flat(outlined(g))
}

// 23: a park — seen from above: lawns inside the fence, the gravel ring path, a pond with its footbridge,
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

// 24: a night shop — a narrow shop house at night: the lit shop window full of bottles, a red neon
//     sign, the flat dark above it but for one window
function icon_nightshop() {
  const g = blank()
  rectfill(g, 0, 0, 15, 15, 17)                // night
  pixel(g, 1, 1, 7); pixel(g, 13, 2, 7)        // stars
  rectfill(g, 3, 2, 12, 15, 4)                 // the shop house (brick)
  rectfill(g, 5, 4, 6, 5, 20); rectfill(g, 9, 4, 10, 5, 10)   // the flat's windows, one lit
  line(g, 4, 7, 11, 7, 8)                      // the neon sign
  rectfill(g, 4, 9, 8, 13, 10)                 // the lit shop window
  for (let x = 5; x <= 8; x++) pixel(g, x, 11, x % 2 ? 11 : 9)   // bottles on the shelf
  rectfill(g, 10, 10, 11, 15, 20)              // the door
  return flat(outlined(g))
}

// 25: a restaurant — a striped awning over the window, tables with checked cloths, a fork and knife sign
function icon_restaurant() {
  const g = blank()
  rectfill(g, 0, 3, 15, 15, 4)                 // the house (brick)
  for (let x = 0; x <= 15; x++) line(g, x, 4, x, 6, x % 2 ? 8 : 7)   // the striped awning
  rectfill(g, 1, 7, 10, 13, 10)                // the lit window
  rectfill(g, 2, 11, 4, 11, 8); rectfill(g, 6, 11, 8, 11, 8)   // tables with red cloths
  pixel(g, 3, 10, 7); pixel(g, 7, 10, 7)       // plates
  rectfill(g, 12, 9, 14, 15, 20)               // the door
  line(g, 13, 0, 13, 2, 6); line(g, 11, 0, 11, 2, 6)   // fork and knife on the sign
  return flat(outlined(g))
}
// 26: a luxe restaurant — a dark facade, a black canopy over the door, gold letters, a bay tree either side
function icon_luxe() {
  const g = blank()
  rectfill(g, 0, 2, 15, 15, 1)                 // the dark facade
  line(g, 2, 4, 13, 4, 10)                     // gold letters
  rectfill(g, 1, 7, 4, 12, 12); rectfill(g, 11, 7, 14, 12, 12)   // tall windows
  rectfill(g, 6, 6, 9, 7, 0); line(g, 5, 6, 10, 6, 0)            // the black canopy
  rectfill(g, 7, 8, 8, 15, 9)                  // the door, warm light
  pixel(g, 5, 13, 3); pixel(g, 5, 14, 4); pixel(g, 10, 13, 3); pixel(g, 10, 14, 4)   // bay trees in pots
  return flat(outlined(g))
}

// 27: brownstones — two narrow brown sandstone houses with tall windows, cornices, and their stoops
function icon_brownstone() {
  const g = blank()
  rectfill(g, 0, 1, 15, 13, 4)                 // brown sandstone
  line(g, 0, 1, 15, 1, 5); line(g, 0, 2, 15, 2, 20)   // the cornice
  line(g, 7, 1, 7, 13, 20)                     // the party wall
  for (const ox of [0, 8]) {
    for (let y = 4; y <= 9; y += 3) { rectfill(g, ox + 1, y, ox + 2, y + 1, 12); rectfill(g, ox + 4, y, ox + 5, y + 1, 12) }   // windows
    rectfill(g, ox + 4, 10, ox + 5, 12, 20)    // the parlor door
    line(g, ox + 3, 13, ox + 6, 13, 6); line(g, ox + 3, 14, ox + 6, 14, 6); line(g, ox + 2, 15, ox + 6, 15, 6)   // the stoop's steps
  }
  return flat(outlined(g))
}

// 28: a villa — a 1930s villa with a big hipped roof, white walls, the garage beside it, a lawn, a tree
function icon_villa() {
  const g = blank()
  rectfill(g, 0, 12, 15, 15, 11)               // the lawn
  for (let y = 2; y <= 6; y++) line(g, 6 - y + 2, y, 9 + y - 2, y, 8)   // the hipped roof (red tiles)
  rectfill(g, 2, 7, 11, 12, 7)                 // white walls
  rectfill(g, 3, 8, 4, 9, 12); rectfill(g, 9, 8, 10, 9, 12)   // windows
  rectfill(g, 6, 9, 7, 12, 4)                  // the front door
  rectfill(g, 12, 9, 15, 12, 6); line(g, 12, 9, 15, 9, 5); rectfill(g, 13, 10, 14, 12, 5)   // the garage
  pixel(g, 1, 9, 3); pixel(g, 0, 10, 3); pixel(g, 1, 10, 3); pixel(g, 1, 11, 4)   // a tree
  return flat(outlined(g))
}

// 29: a police station — a brick front, the blue sign with a white band, the blue lamp over the door
function icon_police() {
  const g = blank()
  rectfill(g, 1, 5, 14, 15, 4)                 // brick
  rectfill(g, 1, 6, 14, 8, 28); line(g, 2, 7, 13, 7, 7)   // the blue sign, a white band
  rectfill(g, 3, 10, 5, 12, 12); rectfill(g, 10, 10, 12, 12, 12)   // windows
  rectfill(g, 7, 11, 8, 15, 5)                 // the door
  pixel(g, 7, 9, 12); pixel(g, 8, 9, 12); pixel(g, 7, 10, 28); pixel(g, 8, 10, 28)   // the lamp
  line(g, 0, 4, 15, 4, 5)                      // the flat roof
  return flat(outlined(g))
}

// 30: a koepel prison — the great round dome over its drum of cell windows, a lantern on top, the wall
function icon_koepel() {
  const g = blank()
  for (let y = 3; y <= 8; y++) { const h = Math.round(Math.sqrt(36 - (8 - y) * (8 - y))); line(g, 8 - h, y, 7 + h, y, 22) }   // the dome
  rectfill(g, 7, 1, 8, 2, 6)                   // the lantern
  rectfill(g, 2, 9, 13, 13, 4)                 // the drum, brick
  for (const x of [3, 5, 7, 9, 11]) { pixel(g, x, 10, 12); pixel(g, x, 12, 12) }   // two rings of cell windows
  line(g, 0, 14, 15, 14, 5); line(g, 0, 15, 15, 15, 5)   // the wall
  return flat(outlined(g))
}

// 31: a bar — a brown front at night, the warm yellow window, a red neon beer sign
function icon_bar() {
  const g = blank()
  rectfill(g, 0, 0, 15, 15, 1)                 // night
  rectfill(g, 1, 4, 14, 15, 20)                // the brown front
  rectfill(g, 2, 8, 9, 13, 10); line(g, 2, 11, 9, 11, 9)   // the window, lamp-lit
  rectfill(g, 11, 9, 13, 15, 4)                // the door
  line(g, 3, 6, 8, 6, 8); pixel(g, 2, 5, 8); pixel(g, 9, 5, 8)   // the neon
  pixel(g, 13, 1, 7)
  return flat(outlined(g))
}

// 32: a club — a black front, purple neon, the doorman's rope, the queue
function icon_club() {
  const g = blank()
  rectfill(g, 0, 0, 15, 15, 1)
  rectfill(g, 1, 3, 14, 13, 17)                // black front
  line(g, 2, 5, 13, 5, 14); line(g, 2, 6, 13, 6, 13)   // the neon band
  rectfill(g, 6, 8, 9, 13, 2)                  // the door
  line(g, 10, 11, 14, 11, 8); pixel(g, 10, 12, 6); pixel(g, 14, 12, 6)   // the rope
  pixel(g, 1, 14, 12); pixel(g, 1, 13, 12); pixel(g, 3, 14, 11); pixel(g, 3, 13, 11)   // the queue
  line(g, 0, 15, 15, 15, 5)
  return flat(outlined(g))
}

// 33: a coffeeshop — a shop front with frosted windows (nothing on show), a small green leaf over the door
function icon_coffeeshop() {
  const g = blank()
  rectfill(g, 1, 3, 14, 15, 4)                 // brick
  rectfill(g, 2, 8, 8, 13, 6); line(g, 2, 10, 8, 10, 7)   // frosted glass
  rectfill(g, 10, 8, 13, 15, 20)               // the door
  for (const [x, y] of [[11, 2], [11, 3], [11, 4], [11, 5], [9, 3], [10, 4], [13, 3], [12, 4], [8, 5], [9, 5], [10, 5], [12, 5], [13, 5], [14, 5]]) pixel(g, x, y, 11)
  pixel(g, 11, 6, 3); pixel(g, 11, 7, 3)   // the leaf, on its stem
  line(g, 1, 2, 14, 2, 5)
  return flat(outlined(g))
}

// 34: public space — a bus shelter under a street lamp at night, a bush beside it
function icon_public() {
  const g = blank()
  rectfill(g, 0, 0, 15, 15, 1)                 // night
  line(g, 2, 2, 2, 14, 5); rectfill(g, 1, 1, 3, 1, 10); pixel(g, 2, 2, 23)   // the lamp post, its light
  line(g, 6, 7, 14, 7, 6)                      // the shelter's roof
  rectfill(g, 7, 8, 13, 13, 12); line(g, 7, 11, 13, 11, 28)   // its glass back
  line(g, 8, 12, 12, 12, 4)                    // the bench
  rectfill(g, 0, 13, 4, 14, 3); pixel(g, 1, 12, 3); pixel(g, 3, 12, 11)   // a bush
  line(g, 0, 15, 15, 15, 5)                    // the pavement
  return flat(outlined(g))
}

// 35: a casino — a windowless gold box, the red neon name, a roulette wheel, the eye above
function icon_casino() {
  const g = blank()
  rectfill(g, 0, 0, 15, 15, 1)                 // night
  rectfill(g, 1, 4, 14, 15, 9)                 // the box, no windows
  line(g, 2, 6, 13, 6, 8)                      // the neon
  circlefill(g, 8, 11, 3, 10); circlefill(g, 8, 11, 2, 3); pixel(g, 8, 11, 7); pixel(g, 7, 10, 8); pixel(g, 9, 12, 17)   // the wheel
  rectfill(g, 6, 1, 9, 2, 6); pixel(g, 7, 2, 17); pixel(g, 8, 2, 17)   // the eye in the sky
  return flat(outlined(g))
}

module.exports = {
  screenW: 480, screenH: 300, scale: 3,
  cellW: 16, cellH: 16,
  sprites: { 0: icon_galerij(), 1: icon_row(), 2: icon_market(), 3: icon_portiek(), 4: icon_cafe(), 5: icon_factory(), 6: icon_atelier(), 7: icon_camping(), 8: icon_shelter(), 9: icon_prison(), 10: icon_station(), 11: icon_mall(), 12: icon_castle(), 13: icon_unite(), 14: icon_kommunalka(), 15: icon_narkomfin(), 16: icon_khrushch(), 17: icon_microrayon(), 18: icon_fkitchen(), 19: icon_office(), 20: icon_school(), 21: icon_gp(), 22: icon_hospital(), 23: icon_park(), 24: icon_nightshop(), 25: icon_restaurant(), 26: icon_luxe(), 27: icon_brownstone(), 28: icon_villa(), 29: icon_police(), 30: icon_koepel(), 31: icon_bar(), 32: icon_club(), 33: icon_coffeeshop(), 34: icon_public(), 35: icon_casino() },
}
