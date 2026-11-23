/* de:meta
{
  "slug": "nk-build",
  "title": "NavKit building generator: homes, street, shops, mall, works, camping, shelter, prison, station, castle, brutalist slab, kommunalka, dom-kommuna, khrushchyovka, microrayon, factory-kitchen, office block, primary school, GP practice, hospital, park, night shop, restaurants, brownstones, villa, police station, koepel prison, bar, club, coffeeshop, public space, casino; V ages any of them: vacant, broken into, squatted, anti-kraak",
  "status": "active",
  "created": "2026-11-23",
  "kind": ["probe"],
  "collection": ["navkit-design"],
  "teaches": ["dungeon-generation"],
  "lineage": "The stamping step navkit's island.md says is missing: lot in, building out, in navkit's own cell vocabulary (runtime/nkbuild/). First of a 1999 city catalogue; design in docs/design/nk-building-generator.md. The galerijflat archetype comes from docs/design/galerijflat.md.",
  "description": {
    "summary": "Rules grow 1999 Dutch buildings (a gallery-access flat, a street row of houses and shops) cell for cell in navkit's world format, and checks judge them as navkit would.",
    "detail": "Lot in, building out: a plinth of storage boxes and a bike shed, a stair and lift core (stairs are navkit ramps, the roof hatch a ladder), an open gallery on every floor, and flats whose size picks a household that picks the furniture. Everything is navkit's CellType / MaterialType / FurnitureType / WorkshopType with the same numbers. What 1999 needs and navkit lacks (concrete, railings, sofas, double beds) is written as PROPOSED vocabulary and counted into the 'navkit would need' list. The checks re-run a faithful port of navkit's room detector: OK = navkit names the room right, GAP = navkit's vocabulary can't say it yet, BUG = the generator's fault (a leak, a merge, something unreachable). A STREET ROW (B) adds row houses and shops with a flat above (grocer, bakery, greengrocer, snack bar): doors carry locks, rooms are public or private, and the checks walk the street as a stranger (must never reach a private room), as each household (must reach every room it owns) and as a delivery from the back alley (must reach the stockroom without crossing the shop); each shop must be able to sell, show its goods and make them. A SUPERMARKET (B again) is self-service: in through a one-way turnstile, out only past a checkout; the checks prove goods can't leave without passing a till, every product is reachable, two carts can pass at every shelf, every till has room for a queue, the bottle machine is reachable and the staff have a wc, water and a seat at a table. A PORTIEKFLAT is the 1950s walk-up: stairwells side by side, two flats per landing, each stairwell with its own street door whose key only its own households hold; the checks prove a neighbour from the next stairwell can't get in and no household can walk into another's flat. A CAFE is a double-width corner lot of the street row: a bar with stools and a beer tap, tables, public toilets, a kitchen whose door opens behind the bar, a terrace on the pavement, the owner's flat above; the checks prove every guest seat is usable, there are enough guest toilets with a sink, and food reaches every table without passing the toilets. A FACTORY runs a production line of navkit's own workshops (sawmill and carpenter for furniture, a kiln for bricks, rope makers, a loom and a tailor for clothing) joined by conveyor belts, with hoppers, a raw and a finished store and loading doors on the yard; a check simulates the goods with navkit's belt rules (a line takes from the pile behind its start, a pile at its end must accept the load or it jams) and proves every workshop gets its input, the finished goods reach their store, and workers, fuel and lorries can get where they must. A GARMENT ATELIER comes legal or as a SWEATSHOP (M): the same back-street workshop with sewing machines upstairs; workplace NORMS (space per worker, toilets per worker, daylight, two independent ways out in a fire with no keys, nobody sleeping at work, a place to eat) pass for the legal one and name exactly what the sweatshop breaks. A CAMPING is a fenced field of pitches along gravel lanes, hedges between them, tents, touring caravans and mobile homes, taps and power posts in the hedge gaps, a sanitary block per band and a reception at the gate; camping norms check beds, a tap within 25 m, caravans within cable reach of power, sanitary within 100 m and enough of it, 3 m between neighbours' tents and caravans, and a fire engine that can get within hose reach of every one. A NIGHT SHELTER opens its street door from 17:00 to 09:00 (opening hours, checked with a clock), lets guests in only past an intake desk, has a soup kitchen and a men's and a women's wing that meet only on the landing; shelter norms check night access to every bed, closed by day, the intake, the two sides apart, space and a locker per bed, washing, two independent ways out of every dormitory, and seats to feed everyone in two sittings. A PRISON is the shelter turned inside out: a perimeter wall, a gatehouse with a staff sally port and a visitor airlock to the visiting room, two cell wings with their own yards and a sports field; doors pass inmates only in association hours, and secure doors are released by staff in a fire; prison norms check that no inmate reaches the street, the wings never meet, every way out runs through an airlock, visitors reach only the visiting room, every cell has two ways out in a fire, and cells, showers and yards are there. A STATION is 1:1 with navkit's own trains: real track and platform cells, judged by a port of navkit's stop detection, with a hall, a footbridge with stairs and lifts, and ticket barriers optional (Dutch stations had none in 1999); station norms check every platform is reached without walking on the tracks, step-free by lift, with two ways off, tickets before the barriers and no way past them. The port found a navkit bug (stops claiming backwards over each other on a platform below its track), since fixed in navkit and mirrored here. A SHOPPING MALL puts many businesses under one landlord: a covered arcade with a food court, a gallery upstairs round an atrium with escalators and a lift, a two-storey department store as the anchor, fire stairs, public toilets, and behind the shops a service corridor with a goods lift that every tenant's key opens; the shop checks run per tenant (no tenant gets into another's stockroom, deliveries come in the back), and mall norms check the public never reaches the service side, the hours (the arcade open at 19:00 with the shops shut, nothing at 22:00), every upstairs shop by the mall's own stairs and step-free, two independent ways out of the arcade, the gallery and every shop, toilets and a food court. Stairs follow navkit's ramp rule: a ramp is entered and left only at its ends. A CASTLE (a Dutch water castle, or M for a stone keep) is generated variation-first: the seed picks the moat, the gate's place, the great tower, which wall each range stands against, where the keep and the well go, and the panel says what it chose; a moat of navkit water and a drawbridge, a curtain wall with corner towers and a wall walk, ranges round a courtyard (great hall and kitchen, the lord, the garrison, chapel, stables); castle norms check the shut gate and the moat each keep everyone out on their own, the public reaches only the courtyard and chapel, the defenders reach every metre of the wall walk with no single door cutting it off, a well, food and beds for all, the lord apart from the barracks, and a keep entered only a storey up with its own water and stores. A BRUTALIST SLAB after Le Corbusier's Unite d'Habitation stands on pilotis: duplex flats interlock round an interior corridor on every third floor (one flat up a stair, its neighbour down one, each with windows on both facades), a shopping street runs through the middle of the block, a nursery and a paddling pool sit on the roof terrace; slab norms check every flat's door is reached step-free by lift, the public reaches the street but never a residents' corridor, shopkeepers can stock up the goods lift before opening, nowhere a resident walks borders a drop, and every corridor has two ways out. A KOMMUNALKA divides a pre-revolution apartment house's big flats among families: a room each behind its own key, a shared kitchen (a stove per two families, a table each), one bathroom and toilet per floor; the household checks count the shared rooms for the families of that floor, and kommunalka norms check 9 m2 a person, the stoves and tables, the morning queue for the bathroom and toilet, and two ways out (M crowds it: the norms say what breaks). A DOM-KOMMUNA after the Narkomfin building is a slab of split-level flats on pilotis, family flats with a kitchen and small flats without one, joined by a covered bridge to a communal block (canteen and kitchen, laundry, library, gym, nursery); the shared kitchen counts for every household, so a flat without a stove can cook exactly when the canteen serves it, and commune norms check the canteen seats half the commune, everything is reached indoors, and every corridor has two ways out. A KHRUSHCHYOVKA is assembled from a catalogue, the way the panel blocks were designed: three flat plans on a 4 m axis grid paired round stairs into typical sections, a row of sections picked by the seed, five storeys and no lift; panel norms check the lift rule, 9 m2 of living area a person, no bedroom passed through (the walk-through living room is the type's own), and every bearing wall on the grid. A MICRORAYON courtyard puts three of those blocks round a kindergarten, playgrounds and a gastronom on the corner (the blocks turned so every entrance faces the yard); district norms walk the ground from every entrance: the kindergarten within 300 m, the shop within 500, a playground within 60, and no window sees another block within 30 m. A FACTORY-KITCHEN (fabrika-kukhnya, Leningrad 1930) cooks for a whole district: three hearth lines in navkit's own terms (a raw store, a belt into a hopper, a hearth baking bread, cooking lentil soup or meat, a belt to a finished-food store with a dispatch door for the thermos containers), a dumbwaiter up to the servery, and a public canteen over the whole upper floor with its own stair and guest toilets; the goods check simulates every line, and kitchen norms check that every food store reaches the servery without crossing the canteen and that the canteen seats at least forty. An OFFICE BLOCK after Rotterdam's Groot Handelsgebouw (1953, then the largest collective business building in the Netherlands) puts many firms under one landlord, each an office with desks by the windows, a showroom for the buyers and a storeroom, round an inner court with galleries on every floor; lorries drive into the court through passages under the end cores, goods lifts take the stock up, a porter sits by the only way from the hall to the lifts, and the roof is a terrace with the staff canteen; office norms check every visitor passes the porter, the showrooms are open by day and the building shut at night, step-free, every storeroom reached by trolley from the yard, a lorry gets through, big offices have two doors, every gallery two ways out, every desk within 6 m of a window, toilets per floor and canteen seats. A PRIMARY SCHOOL (a 1990s Dutch basisschool, one or two streams of eight groups) has the infants' wing with their own toilets and their own fenced yard, classrooms facing the schoolyard, a hall that widens into the aula at the front door, the teachers' room, the head's office, the pupils' toilets, a motor-play room, a library and a gym with changing rooms; the gate in the playground fence opens only 8-9; school norms check every group has its room and its seats at tables, 2 m2 a pupil, daylight at every seat, toilets per floor, the infants' toilets and yard without crossing the hall, 3 m2 of yard a pupil, the fence holding at break, the teachers' room, the gym reached indoors, two ways out and the hours. A GP PRACTICE (a 1990s Dutch group practice of 2-5 doctors) keeps two routes apart: the patients from the street through the hall with the intake desk, the waiting room and the patients' corridor, the staff from the back alley along a staff corridor behind the consulting rooms; each consulting room has its treatment room behind it, entered only through it; a pharmacy is next door; practice norms check the intake desk, 4 waiting places a doctor, that nobody passes through someone else's consultation, every treatment room behind its consulting room, the staff's route, a patients' toilet, two ways out and the hours. A HOSPITAL (a 1990s Dutch general hospital as a slab) has on every floor a bed-wide corridor with rooms on both sides, a stair at each end and the core in the middle (the main stair, two bed lifts, two visitors' lifts); on the ground floor the entrance hall, the outpatient clinics and the emergency department with its ambulance bay; on the first floor the operating suite, a clean zone entered only through the changing rooms or the patient transfer; above it the wards (4-bed and single rooms with double doors, the nurses' station in the middle of the unit, a sluice room, bathroom, toilets, pantry, the day room over the hall); hospital norms push a bed through it (2 x 2, no steps, through double doors and the bed lifts) to every patient room and theatre, again with either bed lift out, check the clean zone, the wards (beds per room, space, a sink, daylight, toilets, sluice, station, pantry), every room near its nurses' station, the visiting hours, the ambulance's own way in and two ways out of every corridor. A PARK (a Dutch city park) has an iron fence with a hedge, gates open 7-23 (a 3 m main gate for the park's van), a gravel ring path, a central path crossing the pond on a railed footbridge, lawns with trees, benches along the paths, a fenced playground away from the water, and a tea house (the street row's cafe, its keeper's flat above) on the ring path; park norms check the gates, closed at night, every gate, bench, the playground and the tea house on the paths alone, a bench every 25 m, no path along deep water without a railing, the playground fenced and 20 m from deep water, half the benches in the shade, a public toilet, and the van to the tea house. A NIGHT SHOP (a Dutch avondwinkel, an off-licence) is a narrow shop house open 16:00-01:00 with the shopkeeper's family on the two floors above: beer in open fridges, crisps on the shelves, the spirits and tobacco behind a counter that runs wall to wall with a flap; night-shop norms check the hours (open late, shut by day), that no customer reaches the spirits, that the counter sees the street door, and the cold beer. A RESTAURANT comes plain or LUXE: a back-of-house strip (cold store, dry store with the back door, the staff's changing room with its own door, a staff wc; luxe: a wine room), the kitchen with its cooking line as an island and the pass at the service door, the dining room with the bar (the waiters come out behind it), guest toilets and tables on a grid; the plain one has a terrace, the luxe one an entrance with the maitre d's desk and a cloakroom, wider tables for two and four, and a service lobby round a corner so no guest sees into the kitchen; restaurant norms check the covers, the floor per cover, the kitchen's share of the dining room, every table within reach of the kitchen, two ways out, and for the luxe one the cloakroom and the screened kitchen. A row of BROWNSTONES (New York rowhouses in brown sandstone) has on each 8 m lot a stair hall along one party wall, a front and a rear room joined by a wide door, a bathroom behind the stair, four storeys, the STOOP up from the sidewalk to the parlor floor with the garden level's door under it, and a fenced yard behind; the seed makes each house a single family's, converted (a garden apartment and the owners' triplex) or flats off a common stair, and a house of more than one household gets an iron FIRE ESCAPE down the back into the yard; brownstone norms check the stoops, two ways out for every household above the garden level, and a window in every bedroom and living room. A VILLA (a 1930s or a modern detached house) stands in its own fenced garden: the front garden behind a gate any caller may open, a gravel drive up to the garage beside the house, locked side gates into the back garden with the terrace and the trees; inside, the hall and its stair, a study, the kitchen beside the garage, the living and dining rooms at the back, upstairs the master bedroom with its en-suite, two more bedrooms and the family bathroom; villa norms check the car into the garage, the terrace off the living room, the back garden private, the doorbell reachable, the en-suite, and the groceries from the garage to the kitchen without crossing the living room. A POLICE STATION (a 1990s Dutch politiebureau) keeps three people apart: the public, the arrested and the staff between them. The van drives into a closed garage off the alley (the sally port), the arrested are booked at the custody desk and held in the cells along the back, with two interview rooms either side of an observation room behind one-way glass, the forensic doctor and a walled airing yard, all inside a custody block that every way in or out passes the desk; the public come in at the front to the hall with the front desk behind a counter window and the report rooms, each with a door from the hall for the victim and one from the staff passage for the officer; upstairs the team room, the detectives, the canteen, the archive and the chief; police norms check the desk and the report rooms open to the public and nothing else, the officer reaching a report room without crossing the hall, the van straight into its garage and the arrested from it to the cells inside the block, no glass between their way and the street, every cell (9 m2, a bed, a toilet, within the rounds of the custody desk), the custody block closed but for the desk, two interview rooms watched through one-way glass, an airing yard open to the sky, two ways out of every cell in a fire, and the weapons room off the changing room with no window. A KOEPEL PRISON (the Dutch domed panopticons of Breda, Arnhem and Haarlem) puts the cells in rings along a round outer wall, three or four storeys of them, their doors on ring galleries round an open hall with a glass guard post in the middle of its floor; two stairs in the ring, a shower room on every gallery, a passage north to the walled airing yard and one south along a corridor to the front building with the gatehouse; it is judged by the prison norms, plus SIGHT: from the post every cell door on every gallery is in plain view. A BAR (a Dutch kroeg with two flats above, or a CLUB with a dance floor, a DJ and a cloakroom) has the stock with the back door for the kegs and the staff's corner, a fire exit corridor, the guest toilets and a smoking room in the back band, the bar counter along one wall (stools, the taps behind it, a flap at its end), and a vestibule at the front with the doorman and two doors in series; bar norms check the door policy (every way in passes the doorman), the sound lock (two doors between the music and the street), a smoking room nobody passes through and that serves nothing, a toilet per 100 guests, the bartender reaching the taps from the stock while no guest can, two ways out, and a club's cloakroom. A COFFEESHOP is judged by the AHOJ-G criteria a Dutch coffeeshop is tolerated under, as far as a plan shows them: the ID check at the door that every way in passes (no one under 18), never more than 500 g in the house and the safe out of the customers' reach, no alcohol, the counter reached and the stockroom not, enough seats to smoke inside (no overlast in the street), and the hours; and the second reading says whether a lit window sees the back door, where the stock the law tolerates selling but not buying comes in. PUBLIC SPACE is a street of the small public things a rough sleeper reads as shelter and a robber as cover: a bus shelter, a plantsoen with bushes and hedges, a tunnel under the railway dike, a parking lot with lock-up garages and the alley behind them, a shop parade with doorway recesses, and across the road a row of houses whose windows watch it; M switches the same street between AS BUILT (an advertising panel, bushes up to the paths, a hedged parking, a dark dogleg tunnel, deep recesses, two lamps), SAFE DESIGN (the rules of the Dutch police for public space: glass, planting kept back, see-through fences, a wide straight lit tunnel, flush doorways, gated alleys, a lamp wherever a way is dark) and HOSTILE (safe, plus armrests on the benches and night grilles in the recesses); the panel counts, piece by piece, the places to sleep and to hide at night. A CASINO (a 1990s Holland Casino) has a gaming floor with no windows and no clocks, gaming tables and banks of slot machines under a false ceiling, and above it the EYE IN THE SKY: a catwalk floored with one-way glass, from which an observer sees everything below while from the floor the panels are mirrors (the second reading counts it as watched, and as watched by someone you cannot see); the reception checks ID, the cage pays out through a hatch with the count room behind it and the cash van at the back; casino norms check the eye sees every table and machine, the eye is out of reach and sight of the guests, every way in passes the reception, guests reach the hatch but never the cage, the cash leaves without crossing the floor, no daylight, and two ways out. V ages whatever is on show: VACANT (nobody home, the furniture out, the ground floor boarded, the shops shut), BROKEN INTO (the door nobody watches forced, chosen with the night reading the way a burglar would, the doors inside kicked open), SQUATTED (squatters move into a room with a window behind the forced door, put their own lock on it and bring a bed, a table and a chair: what made a squat a home in Dutch law from 1971 until squatting became a crime in 2010) or ANTI-KRAAK (a guardian lives in one room by the entrance, the building stays locked); the night reading shows what each does to the street. Every building also gets a SECOND READING, at night (TAB: night), for the people the first reading doesn't plan for, after the Dutch police's 1996 safe-housing label (Politiekeurmerk Veilig Wonen): what a stranger reaches at 23:00, which of it some lit window watches, the hiding spots nobody overlooks, the rough sleeper's spots (covered, out of the wind), and every household's way home with the metres nobody watches; where people live it says whether the entrances are shut, the front doors overlooked, the ways home short in the dark, and free of hiding spots.",
    "controls": "click a building icon in the top bar (or B) ·  Q / E level down / up · SPACE new seed · [ ] floors (row: lots, market/factory: depth, cafe: neighbours) · M mix (factory: product, atelier: legal / sweatshop, camping: tents / caravans) · - = lot width (portiek: stairwells) · M mix · R core / entrance side · TAB overlay (plan / navkit verdict / navkit rooms / reach / access / night) · L legend on/off · wheel or Z / X zoom · right-drag pan · hover a cell for details"
  }
}
de:meta */
#include <stdio.h>
#include "studio.h"
#include "ui.h"          // ui_spr_button_styled: the building-kind icons in the top bar
#include "nkbuild/nav.h"
#include "nkbuild/check.h"
#include "nkbuild/galerij.h"
#include "nkbuild/caps.h"
#include "nkbuild/row.h"
#include "nkbuild/access.h"
#include "nkbuild/market.h"
#include "nkbuild/portiek.h"
#include "nkbuild/factory.h"
#include "nkbuild/flow.h"
#include "nkbuild/atelier.h"
#include "nkbuild/norms.h"
#include "nkbuild/camping.h"
#include "nkbuild/shelter.h"
#include "nkbuild/prison.h"
#include "nkbuild/station.h"
#include "nkbuild/mall.h"
#include "nkbuild/castle.h"
#include "nkbuild/unite.h"
#include "nkbuild/kommunalka.h"
#include "nkbuild/narkomfin.h"
#include "nkbuild/khrushch.h"
#include "nkbuild/microrayon.h"
#include "nkbuild/fkitchen.h"
#include "nkbuild/office.h"
#include "nkbuild/school.h"
#include "nkbuild/gp.h"
#include "nkbuild/hospital.h"
#include "nkbuild/park.h"
#include "nkbuild/nightshop.h"
#include "nkbuild/restaurant.h"
#include "nkbuild/brownstone.h"
#include "nkbuild/villa.h"
#include "nkbuild/police.h"
#include "nkbuild/nightlife.h"
#include "nkbuild/public.h"
#include "nkbuild/squat.h"
#include "nkbuild/casino.h"
#include "nkbuild/dark.h"

// nk-build — the building generator bench. See runtime/nkbuild/*.h for the contract.
//
//   [ map: one z-level, top-down, navkit-style; the street runs along the bottom              ]
//   [ lot + controls | navkit's verdict, findings counted | navkit would need (wishlist)       ]

#define BAR_ROW 18 // icons a row
static GalLot lot = { 70, 22, 4, 1, 0, 1 };
static RowLot rlot = { 6, 1, 1 };
static MarketLot mlot = { 46, 34, 1, 1 };
static PortLot plot = { 3, 4, 1, 1 };
static RowLot clot = { 3, 0, 1, SHOP_CAFE + 1 };   // the cafe: lot 0, plus neighbours
static FactoryLot flot = { 64, 32, PROD_CLOTHING, 1 };
static AtelierLot alot = { 12, 18, 1, 1 };
static CampLot klot = { 100, 2, 1, 1 };
static ShelterLot slot = { 32, 20, 1 };
static PrisonLot plot2 = { 84, 1 };
static StationLot tlot = { 90, 4, 0, 1 };
static MallLot wlot = { 96, 1 };
static CastleLot xlot = { 96, 58, 0, 1 };
static UniteLot ulot = { 80, 2, 1 };
static KommLot qlot = { 40, 4, 0, 1 };
static NarkLot nlot = { 70, 1 };
static KhrLot hlot = { 3, 5, 1 };
static MicroLot rlot2 = { 2, 1 };
static FkLot fklot = { 64, 1 };
static OfficeLot olot = { 96, 4, 1 };
static SchoolLot slot2 = { 1, 1 };
static GpLot glot = { 3, 1 };
static HospLot hlot2 = { 104, 2, 1 };
static ParkLot klot2 = { 104, 72, 1 };
static NightLot nlot2 = { 9, 1 };
static RestLot rlotP = { 18, 0, 1 }, rlotX = { 24, 1, 1 };
static BrownLot blot2 = { 4, 1 };
static VillaLot vlot2 = { 48, 56, 1 };
static PoliceLot polot = { 6, 1 };
static PrisonLot klot3 = { 60, 1, 1 };   // the koepel
static BarLot barlot = { 16, 0, 1 }, clublot = { 22, 1, 1 };
static CoffeeLot coflot = { 14, 1 };
static PubLot publot = { 0, 1 };
static CasinoLot caslot = { 56, 1 };
#define NKINDS 36
static const char *KIND_NAME[NKINDS] = { "GALERIJFLAT", "STREET ROW", "SUPERMARKET", "PORTIEKFLAT", "CAFE", "FACTORY", "GARMENT ATELIER", "CAMPING", "NIGHT SHELTER", "PRISON", "STATION", "SHOPPING MALL", "CASTLE", "BRUTALIST SLAB", "KOMMUNALKA", "DOM-KOMMUNA", "KHRUSHCHYOVKA", "MICRORAYON", "FACTORY-KITCHEN", "OFFICE BLOCK", "PRIMARY SCHOOL", "GP PRACTICE", "HOSPITAL", "PARK", "NIGHT SHOP", "RESTAURANT", "LUXE RESTAURANT", "BROWNSTONES", "VILLA", "POLICE STATION", "KOEPEL PRISON", "BAR", "CLUB", "COFFEESHOP", "PUBLIC SPACE", "CASINO" };
static const int BAR_ORDER[NKINDS] = { 0, 3, 27, 28, 13, 14, 15, 16, 17, 1, 4, 31, 32, 33, 35, 25, 26, 24, 20, 21, 22, 23, 2, 11, 5, 18, 19, 6, 7, 8, 29, 9, 30, 10, 12, 34 };   // homes (+ the slab), street + cafe (+ the school), shops (market, mall), works (+ the factory-kitchen, the office block), camping, shelter, police, prison, koepel, station, castle
static int bkind = 0;   // 0 = galerijflat, 1 = street row, 2 = supermarket, 3 = portiekflat, 4 = cafe, 5 = factory, 6 = atelier, 7 = camping, 8 = night shelter, 9 = prison, 10 = station, 11 = mall, 12 = castle, 13 = brutalist slab (unite), 14 = kommunalka, 15 = dom-kommuna (narkomfin), 16 = khrushchyovka, 17 = microrayon, 18 = factory-kitchen, 19 = office block, 20 = primary school, 21 = GP practice, 22 = hospital, 23 = park, 24 = night shop, 25 = restaurant, 26 = luxe restaurant, 27 = brownstones, 28 = villa, 29 = police station, 30 = koepel prison, 31 = bar, 32 = club, 33 = coffeeshop, 34 = public space, 35 = casino
// the bench's hooks (nkbuild/bench.h)
#define BN_KHR_AXIS (bkind == 16 ? kh_axis0 : -1)
#define BN_FLATS (bkind == 0 || bkind == 3)
#define BN_LOCK_LOT (bkind != 0)
#define BN_ROUTE_FAIL ((bkind == 5 && fac_routeFail > 0) || (bkind == 18 && fk_routeFail > 0))
#define BN_STRICT (!(bkind == 6 && alot.sweat) && !(bkind == 14 && qlot.crowded) && !(bkind == 34 && publot.mode == 0))   // deliberate: a sweatshop, a crowded kommunalka, the street as built
#include "nkbuild/bench.h"

static void rebuild(void) {
    nb_gen_reset();
    if (bkind == 0) gal_build(&pf, &lot); else if (bkind == 1) { if (rlot.corner) row_corner_build(&pf, &rlot); else row_build(&pf, &rlot); } else if (bkind == 2) market_build(&pf, &mlot); else if (bkind == 3) port_build(&pf, &plot); else if (bkind == 4) row_build(&pf, &clot); else if (bkind == 5) factory_build(&pf, &flot); else if (bkind == 6) atelier_build(&pf, &alot); else if (bkind == 7) camping_build(&pf, &klot); else if (bkind == 8) shelter_build(&pf, &slot); else if (bkind == 9) prison_build(&pf, &plot2); else if (bkind == 10) station_build(&pf, &tlot); else if (bkind == 11) { if (wlot.lshape) mall_l_build(&pf, &wlot); else mall_build(&pf, &wlot); } else if (bkind == 12) castle_build(&pf, &xlot); else if (bkind == 13) unite_build(&pf, &ulot); else if (bkind == 14) komm_build(&pf, &qlot); else if (bkind == 15) nark_build(&pf, &nlot); else if (bkind == 16) khr_build(&pf, &hlot); else if (bkind == 17) mr_build(&pf, &rlot2); else if (bkind == 18) fk_build(&pf, &fklot); else if (bkind == 19) office_build(&pf, &olot); else if (bkind == 20) school_build(&pf, &slot2); else if (bkind == 21) gp_build(&pf, &glot); else if (bkind == 22) hosp_build(&pf, &hlot2); else if (bkind == 23) park_build(&pf, &klot2); else if (bkind == 24) night_build(&pf, &nlot2); else if (bkind == 27) brown_build(&pf, &blot2); else if (bkind == 28) villa_build(&pf, &vlot2); else if (bkind == 29) police_build(&pf, &polot); else if (bkind == 30) prison_build(&pf, &klot3); else if (bkind == 31) bar_build(&pf, &barlot); else if (bkind == 32) bar_build(&pf, &clublot); else if (bkind == 33) coffee_build(&pf, &coflot); else if (bkind == 34) public_build(&pf, &publot); else if (bkind == 35) casino_build(&pf, &caslot); else rest_build(&pf, bkind == 26 ? &rlotX : &rlotP);
    bn_score();
}

// many seeds at the current lot: how often does the generator make a BUG? Up to 40 seeds, but at most
// ~0.15 s of them (a big L-mall's checks take ~20 ms a seed): a lot change never freezes the bench.
static void sweep(void) {
    float t0 = now();
    static Prefab tmp; GalLot l = lot; RowLot r = rlot; MarketLot mk = mlot; PortLot pt = plot; RowLot cf = clot; FactoryLot fc = flot; AtelierLot at = alot; CampLot kc = klot; ShelterLot sh = slot; PrisonLot pr = plot2; StationLot tl = tlot; MallLot wl = wlot; CastleLot xl = xlot; UniteLot ul = ulot; KommLot ql = qlot; NarkLot nl = nlot; KhrLot hl = hlot; MicroLot ml2 = rlot2; FkLot fk = fklot; OfficeLot ol = olot; SchoolLot sl2 = slot2; GpLot gl = glot; HospLot hl2 = hlot2; ParkLot kl2 = klot2; NightLot nl2 = nlot2; RestLot rl2 = bkind == 26 ? rlotX : rlotP; BrownLot bl2 = blot2; VillaLot vl2 = vlot2; PoliceLot po2 = polot; PrisonLot kp3 = klot3; BarLot ba3 = bkind == 32 ? clublot : barlot; CoffeeLot cf3 = coflot; PubLot pl3 = publot; CasinoLot ca3 = caslot; seedsTried = 40; seedsBuggy = 0; seedsWorst = 0;
    for (int s = 1; s <= seedsTried; s++) {
        if (bkind == 0) { l.seed = 1000 + s; gal_build(&tmp, &l); }
        else if (bkind == 1) { r.seed = 1000 + s; if (r.corner) row_corner_build(&tmp, &r); else row_build(&tmp, &r); }
        else if (bkind == 2) { mk.seed = 1000 + s; market_build(&tmp, &mk); }
        else if (bkind == 3) { pt.seed = 1000 + s; port_build(&tmp, &pt); }
        else if (bkind == 4) { cf.seed = 1000 + s; row_build(&tmp, &cf); }
        else if (bkind == 5) { fc.seed = 1000 + s; factory_build(&tmp, &fc); }
        else if (bkind == 6) { at.seed = 1000 + s; atelier_build(&tmp, &at); }
        else if (bkind == 7) { kc.seed = 1000 + s; camping_build(&tmp, &kc); }
        else if (bkind == 8) { sh.seed = 1000 + s; shelter_build(&tmp, &sh); }
        else if (bkind == 9) { pr.seed = 1000 + s; prison_build(&tmp, &pr); }
        else if (bkind == 10) { tl.seed = 1000 + s; station_build(&tmp, &tl); }
        else if (bkind == 11) { wl.seed = 1000 + s; if (wl.lshape) mall_l_build(&tmp, &wl); else mall_build(&tmp, &wl); }
        else if (bkind == 12) { xl.seed = 1000 + s; castle_build(&tmp, &xl); }
        else if (bkind == 13) { ul.seed = 1000 + s; unite_build(&tmp, &ul); }
        else if (bkind == 14) { ql.seed = 1000 + s; komm_build(&tmp, &ql); }
        else if (bkind == 15) { nl.seed = 1000 + s; nark_build(&tmp, &nl); }
        else if (bkind == 16) { hl.seed = 1000 + s; khr_build(&tmp, &hl); }
        else if (bkind == 17) { ml2.seed = 1000 + s; mr_build(&tmp, &ml2); }
        else if (bkind == 18) { fk.seed = 1000 + s; fk_build(&tmp, &fk); }
        else if (bkind == 19) { ol.seed = 1000 + s; office_build(&tmp, &ol); }
        else if (bkind == 20) { sl2.seed = 1000 + s; school_build(&tmp, &sl2); }
        else if (bkind == 21) { gl.seed = 1000 + s; gp_build(&tmp, &gl); }
        else if (bkind == 22) { hl2.seed = 1000 + s; hosp_build(&tmp, &hl2); }
        else if (bkind == 23) { kl2.seed = 1000 + s; park_build(&tmp, &kl2); }
        else if (bkind == 24) { nl2.seed = 1000 + s; night_build(&tmp, &nl2); }
        else if (bkind == 27) { bl2.seed = 1000 + s; brown_build(&tmp, &bl2); }
        else if (bkind == 28) { vl2.seed = 1000 + s; villa_build(&tmp, &vl2); }
        else if (bkind == 29) { po2.seed = 1000 + s; police_build(&tmp, &po2); }
        else if (bkind == 30) { kp3.seed = 1000 + s; prison_build(&tmp, &kp3); }
        else if (bkind == 31 || bkind == 32) { ba3.seed = 1000 + s; bar_build(&tmp, &ba3); }
        else if (bkind == 33) { cf3.seed = 1000 + s; coffee_build(&tmp, &cf3); }
        else if (bkind == 34) { pl3.seed = 1000 + s; public_build(&tmp, &pl3); }
        else if (bkind == 35) { ca3.seed = 1000 + s; casino_build(&tmp, &ca3); }
        else { rl2.seed = 1000 + s; rest_build(&tmp, &rl2); }
        if (bn_fails(&tmp)) { seedsBuggy++; if (!seedsWorst) seedsWorst = 1000 + s; }
        if (now() - t0 > 0.15f) { seedsTried = s; break; }
    }
}
static void cart_rebuild(void) { rebuild(); }
static void cart_sweep(void) { sweep(); }
static int cart_norm_lines(int x, int y) { (void)x; return y; }   // (every city norm set is the bench's)

void init(void) { colorkey(0); rebuild(); sweep(); rebuild(); }   // index 0 = transparent for the icons
static void set_kind(int k) { bkind = k; level = (bkind == 0 || bkind == 3) ? 1 : bkind == 13 ? 2 : bkind == 14 ? 1 : bkind == 15 ? 2 : bkind == 16 ? 1 : 0; panX = panY = 0; }   // the slab: its first corridor floor

void update(void) {
    int changed = 0, lotChanged = 0;
    if (keyp('Q') && level > 0) level--;
    if (keyp('E') && level < pf.d - 1) level++;
    if (keyp('V')) { vacancy = (vacancy + 1) % VC_COUNT; changed = 1; }   // V ages whatever is on show
    if (keyp('B')) { int i = 0; while (i < NKINDS && BAR_ORDER[i] != bkind) i++; set_kind(BAR_ORDER[(i + 1) % NKINDS]); lotChanged = 1; }   // B walks the top bar
    if (wantKind >= 0) { if (wantKind != bkind) { set_kind(wantKind); lotChanged = 1; } wantKind = -1; }
    if (bkind == 0) {
        if (keyp(KEY_SPACE)) { lot.seed++; changed = 1; }
        if (keyp('[') && lot.floors > 1) { lot.floors--; lotChanged = 1; }
        if (keyp(']') && lot.floors < 13) { lot.floors++; lotChanged = 1; }
        if (keyp('-') && lot.lotW > 24) { lot.lotW -= 2; lotChanged = 1; }
        if (keyp('=') && lot.lotW < NB_W) { lot.lotW += 2; lotChanged = 1; }
        if (keyp('M')) { lot.mix = (lot.mix + 1) % 3; lotChanged = 1; }
        if (keyp('R')) { lot.towerRight ^= 1; lotChanged = 1; }
    } else if (bkind == 31 || bkind == 32) {
        BarLot *bl = bkind == 32 ? &clublot : &barlot; int lo = bl->club ? 22 : 16, hi = bl->club ? 28 : 18;
        if (keyp(KEY_SPACE)) { bl->seed++; changed = 1; }
        if (keyp('-') && bl->width > lo) { bl->width--; lotChanged = 1; }
        if (keyp('=') && bl->width < hi) { bl->width++; lotChanged = 1; }
    } else if (bkind == 35) {
        if (keyp(KEY_SPACE)) { caslot.seed++; changed = 1; }
        if (keyp('-') && caslot.width > 50) { caslot.width -= 2; lotChanged = 1; }
        if (keyp('=') && caslot.width < 64) { caslot.width += 2; lotChanged = 1; }
    } else if (bkind == 34) {
        if (keyp(KEY_SPACE)) { publot.seed++; changed = 1; }
        if (keyp('M')) { publot.mode = (publot.mode + 1) % 3; lotChanged = 1; }
    } else if (bkind == 33) {
        if (keyp(KEY_SPACE)) { coflot.seed++; changed = 1; }
        if (keyp('-') && coflot.width > 14) { coflot.width--; lotChanged = 1; }
        if (keyp('=') && coflot.width < 16) { coflot.width++; lotChanged = 1; }
    } else if (bkind == 30) {
        if (keyp(KEY_SPACE)) { klot3.seed++; changed = 1; }
        if (keyp('-') && klot3.width > 56) { klot3.width -= 2; lotChanged = 1; }
        if (keyp('=') && klot3.width < 64) { klot3.width += 2; lotChanged = 1; }
    } else if (bkind == 29) {
        if (keyp(KEY_SPACE)) { polot.seed++; changed = 1; }
        if ((keyp('-') || keyp('[')) && polot.cells > 6) { polot.cells--; lotChanged = 1; }
        if ((keyp('=') || keyp(']')) && polot.cells < 7) { polot.cells++; lotChanged = 1; }
    } else if (bkind == 28) {
        if (keyp(KEY_SPACE)) { vlot2.seed++; changed = 1; }
        if (keyp('-') && vlot2.width > 40) { vlot2.width -= 4; lotChanged = 1; }
        if (keyp('=') && vlot2.width < 64) { vlot2.width += 4; lotChanged = 1; }
        if (keyp('[') && vlot2.depth > 48) { vlot2.depth -= 4; lotChanged = 1; }
        if (keyp(']') && vlot2.depth < 72) { vlot2.depth += 4; lotChanged = 1; }
    } else if (bkind == 27) {
        if (keyp(KEY_SPACE)) { blot2.seed++; changed = 1; }
        if (keyp('-') && blot2.houses > 3) { blot2.houses--; lotChanged = 1; }
        if (keyp('=') && blot2.houses < 6) { blot2.houses++; lotChanged = 1; }
    } else if (bkind == 25 || bkind == 26) {
        RestLot *rl = bkind == 26 ? &rlotX : &rlotP;
        if (keyp(KEY_SPACE)) { rl->seed++; changed = 1; }
        if (keyp('-') && rl->width > (rl->luxe ? 20 : 16)) { rl->width -= 2; lotChanged = 1; }
        if (keyp('=') && rl->width < 28) { rl->width += 2; lotChanged = 1; }
    } else if (bkind == 24) {
        if (keyp(KEY_SPACE)) { nlot2.seed++; changed = 1; }
        if (keyp('-') && nlot2.width > 8) { nlot2.width--; lotChanged = 1; }
        if (keyp('=') && nlot2.width < 11) { nlot2.width++; lotChanged = 1; }
    } else if (bkind == 23) {
        if (keyp(KEY_SPACE)) { klot2.seed++; changed = 1; }
        if (keyp('-') && klot2.width > 88) { klot2.width -= 4; lotChanged = 1; }
        if (keyp('=') && klot2.width < 124) { klot2.width += 4; lotChanged = 1; }
        if (keyp('[') && klot2.depth > 64) { klot2.depth -= 4; lotChanged = 1; }
        if (keyp(']') && klot2.depth < 92) { klot2.depth += 4; lotChanged = 1; }
    } else if (bkind == 22) {
        if (keyp(KEY_SPACE)) { hlot2.seed++; changed = 1; }
        if (keyp('-') && hlot2.width > 84) { hlot2.width -= 4; lotChanged = 1; }
        if (keyp('=') && hlot2.width < 124) { hlot2.width += 4; lotChanged = 1; }
        if (keyp('[') && hlot2.wards > 1) { hlot2.wards--; lotChanged = 1; }
        if (keyp(']') && hlot2.wards < 4) { hlot2.wards++; lotChanged = 1; }
    } else if (bkind == 21) {
        if (keyp(KEY_SPACE)) { glot.seed++; changed = 1; }
        if ((keyp('-') || keyp('[')) && glot.doctors > 2) { glot.doctors--; lotChanged = 1; }
        if ((keyp('=') || keyp(']')) && glot.doctors < 5) { glot.doctors++; lotChanged = 1; }
    } else if (bkind == 20) {
        if (keyp(KEY_SPACE)) { slot2.seed++; changed = 1; }
        if ((keyp('-') || keyp('[')) && slot2.streams > 1) { slot2.streams--; lotChanged = 1; }
        if ((keyp('=') || keyp(']')) && slot2.streams < 2) { slot2.streams++; lotChanged = 1; }
    } else if (bkind == 19) {
        if (keyp(KEY_SPACE)) { olot.seed++; changed = 1; }
        if (keyp('-') && olot.width > 72) { olot.width -= 4; lotChanged = 1; }
        if (keyp('=') && olot.width < 124) { olot.width += 4; lotChanged = 1; }
        if (keyp('[') && olot.floors > 2) { olot.floors--; lotChanged = 1; }
        if (keyp(']') && olot.floors < 6) { olot.floors++; lotChanged = 1; }
    } else if (bkind == 18) {
        if (keyp(KEY_SPACE)) { fklot.seed++; changed = 1; }
        if (keyp('-') && fklot.width > 48) { fklot.width -= 4; lotChanged = 1; }
        if (keyp('=') && fklot.width < 124) { fklot.width += 4; lotChanged = 1; }
    } else if (bkind == 17) {
        if (keyp(KEY_SPACE)) { rlot2.seed++; changed = 1; }
        if (keyp('-') && rlot2.sections > 1) { rlot2.sections--; lotChanged = 1; }
        if (keyp('=') && rlot2.sections < 4) { rlot2.sections++; lotChanged = 1; }
    } else if (bkind == 16) {
        if (keyp(KEY_SPACE)) { hlot.seed++; changed = 1; }
        if (keyp('[') && hlot.floors > 2) { hlot.floors--; lotChanged = 1; }
        if (keyp(']') && hlot.floors < 5) { hlot.floors++; lotChanged = 1; }
        if (keyp('-') && hlot.sections > 1) { hlot.sections--; lotChanged = 1; }
        if (keyp('=') && hlot.sections < 6) { hlot.sections++; lotChanged = 1; }
    } else if (bkind == 15) {
        if (keyp(KEY_SPACE)) { nlot.seed++; changed = 1; }
        if (keyp('-') && nlot.length > 56) { nlot.length -= 4; lotChanged = 1; }
        if (keyp('=') && nlot.length < 124) { nlot.length += 4; lotChanged = 1; }
    } else if (bkind == 14) {
        if (keyp(KEY_SPACE)) { qlot.seed++; changed = 1; }
        if (keyp('M')) { qlot.crowded ^= 1; lotChanged = 1; }
        if (keyp('[') && qlot.floors > 2) { qlot.floors--; lotChanged = 1; }
        if (keyp(']') && qlot.floors < 6) { qlot.floors++; lotChanged = 1; }
        if (keyp('-') && qlot.width > 30) { qlot.width -= 2; lotChanged = 1; }
        if (keyp('=') && qlot.width < 64) { qlot.width += 2; lotChanged = 1; }
    } else if (bkind == 13) {
        if (keyp(KEY_SPACE)) { ulot.seed++; changed = 1; }
        if (keyp('[') && ulot.bands > 1) { ulot.bands--; lotChanged = 1; }
        if (keyp(']') && ulot.bands < 4) { ulot.bands++; lotChanged = 1; }
        if (keyp('-') && ulot.length > 50) { ulot.length -= 4; lotChanged = 1; }
        if (keyp('=') && ulot.length < 124) { ulot.length += 4; lotChanged = 1; }
    } else if (bkind == 12) {
        if (keyp(KEY_SPACE)) { xlot.seed++; changed = 1; }
        if (keyp('M')) { xlot.keep ^= 1; lotChanged = 1; }
        if (keyp('-') && xlot.width > 64) { xlot.width -= 4; lotChanged = 1; }
        if (keyp('=') && xlot.width < 124) { xlot.width += 4; lotChanged = 1; }
        if (keyp('[') && xlot.height > 46) { xlot.height -= 2; lotChanged = 1; }
        if (keyp(']') && xlot.height < 62) { xlot.height += 2; lotChanged = 1; }
    } else if (bkind == 11) {
        if (keyp(KEY_SPACE)) { wlot.seed++; changed = 1; }
        if (keyp('K')) { wlot.lshape ^= 1; lotChanged = 1; }
        if (keyp('-') && wlot.width > 80) { wlot.width -= 4; lotChanged = 1; }
        if (keyp('=') && wlot.width < 124) { wlot.width += 4; lotChanged = 1; }
    } else if (bkind == 10) {
        if (keyp(KEY_SPACE)) { tlot.seed++; changed = 1; }
        if (keyp('M')) { tlot.gated ^= 1; lotChanged = 1; }
        if (keyp('[') || keyp(']')) { tlot.tracks = tlot.tracks == 4 ? 2 : 4; lotChanged = 1; }
        if (keyp('-') && tlot.width > 60) { tlot.width -= 4; lotChanged = 1; }
        if (keyp('=') && tlot.width < 124) { tlot.width += 4; lotChanged = 1; }
    } else if (bkind == 9) {
        if (keyp(KEY_SPACE)) { plot2.seed++; changed = 1; }
        if (keyp('-') && plot2.width > 70) { plot2.width -= 4; lotChanged = 1; }
        if (keyp('=') && plot2.width < 120) { plot2.width += 4; lotChanged = 1; }
    } else if (bkind == 8) {
        if (keyp(KEY_SPACE)) { slot.seed++; changed = 1; }
        if (keyp('-') && slot.width > 26) { slot.width -= 2; lotChanged = 1; }
        if (keyp('=') && slot.width < 40) { slot.width += 2; lotChanged = 1; }
        if (keyp('[') && slot.depth > 20) { slot.depth--; lotChanged = 1; }
        if (keyp(']') && slot.depth < 24) { slot.depth++; lotChanged = 1; }
    } else if (bkind == 7) {
        if (keyp(KEY_SPACE)) { klot.seed++; changed = 1; }
        if (keyp('M')) { klot.mix = (klot.mix + 1) % 3; lotChanged = 1; }
        if (keyp('-') && klot.width > 48) { klot.width -= 4; lotChanged = 1; }
        if (keyp('=') && klot.width < NB_W) { klot.width += 4; lotChanged = 1; }
        if (keyp('[') && klot.bands > 1) { klot.bands--; lotChanged = 1; }
        if (keyp(']') && klot.bands < 2) { klot.bands++; lotChanged = 1; }
    } else if (bkind == 6) {
        if (keyp(KEY_SPACE)) { alot.seed++; changed = 1; }
        if (keyp('M')) { alot.sweat ^= 1; lotChanged = 1; }
        if (keyp('-') && alot.width > 10) { alot.width--; lotChanged = 1; }
        if (keyp('=') && alot.width < 16) { alot.width++; lotChanged = 1; }
        if (keyp('[') && alot.depth > 16) { alot.depth--; lotChanged = 1; }
        if (keyp(']') && alot.depth < 24) { alot.depth++; lotChanged = 1; }
    } else if (bkind == 5) {
        if (keyp(KEY_SPACE)) { flot.seed++; changed = 1; }
        if (keyp('M')) { flot.product = (flot.product + 1) % PROD_COUNT; lotChanged = 1; }
        if (keyp('-') && flot.lotW > 40) { flot.lotW -= 2; lotChanged = 1; }
        if (keyp('=') && flot.lotW < NB_W) { flot.lotW += 2; lotChanged = 1; }
        if (keyp('[') && flot.lotH > 30) { flot.lotH--; lotChanged = 1; }
        if (keyp(']') && flot.lotH < NB_H) { flot.lotH++; lotChanged = 1; }
    } else if (bkind == 4) {
        if (keyp(KEY_SPACE)) { clot.seed++; changed = 1; }
        if (keyp('[') && clot.lots > 1) { clot.lots--; lotChanged = 1; }
        if (keyp(']') && clot.lots < 5) { clot.lots++; lotChanged = 1; }
    } else if (bkind == 3) {
        if (keyp(KEY_SPACE)) { plot.seed++; changed = 1; }
        if (keyp('[') && plot.floors > 2) { plot.floors--; lotChanged = 1; }
        if (keyp(']') && plot.floors < 5) { plot.floors++; lotChanged = 1; }
        if (keyp('-') && plot.portieken > 1) { plot.portieken--; lotChanged = 1; }
        if (keyp('=') && plot.portieken < 4) { plot.portieken++; lotChanged = 1; }
        if (keyp('M')) { plot.mix = (plot.mix + 1) % 3; lotChanged = 1; }
    } else if (bkind == 2) {
        if (keyp(KEY_SPACE)) { mlot.seed++; changed = 1; }
        if (keyp('-') && mlot.lotW > 34) { mlot.lotW -= 2; lotChanged = 1; }
        if (keyp('=') && mlot.lotW < NB_W) { mlot.lotW += 2; lotChanged = 1; }
        if (keyp('[') && mlot.lotH > 32) { mlot.lotH--; lotChanged = 1; }
        if (keyp(']') && mlot.lotH < NB_H) { mlot.lotH++; lotChanged = 1; }
        if (keyp('R')) { mlot.entranceRight ^= 1; lotChanged = 1; }
    } else {
        if (keyp(KEY_SPACE)) { rlot.seed++; changed = 1; }
        if (keyp('[') && rlot.lots > 2) { rlot.lots--; lotChanged = 1; }
        if (keyp(']') && rlot.lots < 11) { rlot.lots++; lotChanged = 1; }
        if (keyp('M')) { rlot.mix = (rlot.mix + 1) % 3; lotChanged = 1; }
        if (keyp('C')) { rlot.corner ^= 1; lotChanged = 1; }
    }
    bn_update_common(changed, lotChanged);
}

// the panel's first column: the lot on show
static void cart_lot_panel(int x, int y) {
    static const char *MIX[] = { "small flats", "mixed", "family flats" };
    static const char *RMIX[] = { "all houses", "corner shops", "shopping street" };
    if (bkind == 35) {
        print("CASINO", x, y, CLR_ORANGE); y += 9;
        print(str("%d m, seed %u", caslot.width, caslot.seed), x, y, CLR_WHITE); y += 9;
        print(str("%d tables, %d slots", casS.tables, casS.slots), x, y, CLR_LIGHT_GREY); y += 7;
        print(str("eye: %d m2 seen unseen", darkS.eye), x, y, CLR_LIGHT_GREY); y += 7;
        print("open 12-03, no clocks", x, y, CLR_LIGHT_GREY); y += 7;
        print("Q/E: the catwalk", x, y, CLR_LIGHT_GREY); y += 7;
        y = SCREEN_H - 23;
        print("-= width SPC seed", x, y, CLR_DARK_GREY); y += 7;
        print("TAB: try 'night'", x, y, CLR_DARK_GREY);
    } else if (bkind == 34) {
        print("PUBLIC SPACE", x, y, CLR_ORANGE); y += 9;
        print(str("%s, seed %u", pu_mode_name(publot.mode), publot.seed), x, y, CLR_WHITE); y += 9;
        print("at night: sleep/hide", x, y, CLR_LIGHT_GREY); y += 7;
        for (int zn = 0; zn < PZ_COUNT; zn++) { print(str("%-12s %2d %3d", pz_name(zn), pzSleep[zn], pzHide[zn]), x, y, pzHide[zn] || pzSleep[zn] ? CLR_ORANGE : CLR_LIGHT_GREY); y += 7; }
        y = SCREEN_H - 23;
        print("M design SPC seed", x, y, CLR_DARK_GREY); y += 7;
        print("TAB: try 'night'", x, y, CLR_DARK_GREY);
    } else if (bkind == 31 || bkind == 32) {
        BarLot *bl = bkind == 32 ? &clublot : &barlot;
        print(bl->club ? "CLUB" : "BAR", x, y, CLR_ORANGE); y += 9;
        print(str("%d m, seed %u", bl->width, bl->seed), x, y, CLR_WHITE); y += 9;
        print(str("%d guests, %d wc", barS.guests, barS.toilets), x, y, CLR_LIGHT_GREY); y += 7;
        print(bl->club ? "open 22-05" : "open 16-02", x, y, CLR_LIGHT_GREY); y += 7;
        print(bl->club ? "a DJ, no one above" : "two flats above", x, y, CLR_LIGHT_GREY); y += 7;
        y = SCREEN_H - 23;
        print("-= width SPC seed", x, y, CLR_DARK_GREY); y += 7;
        print("Q/E level TAB view", x, y, CLR_DARK_GREY);
    } else if (bkind == 33) {
        print("COFFEESHOP", x, y, CLR_ORANGE); y += 9;
        print(str("%d m, seed %u", coflot.width, coflot.seed), x, y, CLR_WHITE); y += 9;
        print(str("%d g in the safe", cofS.grams), x, y, CLR_LIGHT_GREY); y += 7;
        print(str("%d seats; flats above", cofS.seats), x, y, CLR_LIGHT_GREY); y += 7;
        print("back door at night:", x, y, CLR_LIGHT_GREY); y += 7;
        print(backSeen > 0 ? "  a window sees it" : "  unseen", x, y, backSeen > 0 ? CLR_LIGHT_GREY : CLR_ORANGE); y += 7;
        y = SCREEN_H - 23;
        print("-= width SPC seed", x, y, CLR_DARK_GREY); y += 7;
        print("Q/E level TAB view", x, y, CLR_DARK_GREY);
    } else if (bkind == 30) {
        print("KOEPEL PRISON", x, y, CLR_ORANGE); y += 9;
        print(str("site %dx%d m", pf.w, pf.h), x, y, CLR_WHITE); y += 7;
        print(str("dome %d m, seed %u", 2 * kp_R, klot3.seed), x, y, CLR_WHITE); y += 9;
        print(str("%d cells, %d storeys", prisn.inmates[1], kp_floors), x, y, CLR_LIGHT_GREY); y += 7;
        print(prisn.can[PR_SIGHT] ? "the post sees every door" : "doors out of sight", x, y, prisn.can[PR_SIGHT] ? CLR_LIGHT_GREY : CLR_ORANGE); y += 7;
        print("Q/E: up the galleries", x, y, CLR_LIGHT_GREY); y += 7;
        y = SCREEN_H - 23;
        print("-= dome SPC seed", x, y, CLR_DARK_GREY); y += 7;
        print("Q/E level TAB view", x, y, CLR_DARK_GREY);
    } else if (bkind == 29) {
        print("POLICE STATION", x, y, CLR_ORANGE); y += 9;
        print(str("lot %dx%d m", pf.w, pf.h), x, y, CLR_WHITE); y += 7;
        print(str("%d cells, seed %u", polS.cells, polot.seed), x, y, CLR_WHITE); y += 9;
        print(str("%d interview rooms%s", po_interviews, po_doctor ? ", doctor" : ""), x, y, CLR_LIGHT_GREY); y += 7;
        print(po_h24 ? "desk open day+night" : "desk open 8-22", x, y, CLR_LIGHT_GREY); y += 7;
        print("Q/E: the offices", x, y, CLR_LIGHT_GREY); y += 7;
        y = SCREEN_H - 23;
        print("-= cells SPC seed", x, y, CLR_DARK_GREY); y += 7;
        print("Q/E level TAB view", x, y, CLR_DARK_GREY);
    } else if (bkind == 28) {
        print("VILLA", x, y, CLR_ORANGE); y += 9;
        print(str("lot %dx%d m", pf.w, pf.h), x, y, CLR_WHITE); y += 7;
        print(str("seed %u", vlot2.seed), x, y, CLR_WHITE); y += 9;
        print(vl_modern ? "modern" : "1930s", x, y, CLR_LIGHT_GREY); y += 7;
        print("garage, terrace", x, y, CLR_LIGHT_GREY); y += 7;
        print("en-suite upstairs", x, y, CLR_LIGHT_GREY); y += 7;
        y = SCREEN_H - 23;
        print("-= width [] depth SPC", x, y, CLR_DARK_GREY); y += 7;
        print("Q/E level TAB view", x, y, CLR_DARK_GREY);
    } else if (bkind == 27) {
        print("BROWNSTONES", x, y, CLR_ORANGE); y += 9;
        print(str("site %dx%d m", pf.w, pf.h), x, y, CLR_WHITE); y += 7;
        print(str("%d houses, seed %u", blot2.houses, blot2.seed), x, y, CLR_WHITE); y += 9;
        print(str("%d households", brownS.households), x, y, CLR_LIGHT_GREY); y += 7;
        print("stoops, fire escapes", x, y, CLR_LIGHT_GREY); y += 7;
        print("Q/E: up the floors", x, y, CLR_LIGHT_GREY); y += 7;
        y = SCREEN_H - 23;
        print("-= houses SPC seed", x, y, CLR_DARK_GREY); y += 7;
        print("Q/E level TAB view", x, y, CLR_DARK_GREY);
    } else if (bkind == 25 || bkind == 26) {
        RestLot *rl = bkind == 26 ? &rlotX : &rlotP;
        print(bkind == 26 ? "LUXE RESTAURANT" : "RESTAURANT", x, y, CLR_ORANGE); y += 9;
        print(str("site %dx%d m", pf.w, pf.h), x, y, CLR_WHITE); y += 7;
        print(str("%d m wide, seed %u", rl->width, rl->seed), x, y, CLR_WHITE); y += 9;
        print(str("%d covers", restS.covers), x, y, CLR_LIGHT_GREY); y += 7;
        print(str("kitchen %d%%", restS.dining ? restS.kitchen * 100 / restS.dining : 0), x, y, CLR_LIGHT_GREY); y += 7;
        print(bkind == 26 ? "cloakroom, screened" : "a terrace, the bar", x, y, CLR_LIGHT_GREY); y += 7;
        y = SCREEN_H - 23;
        print("-= width SPC seed", x, y, CLR_DARK_GREY); y += 7;
        print("Q/E level TAB view", x, y, CLR_DARK_GREY);
    } else if (bkind == 24) {
        print("NIGHT SHOP", x, y, CLR_ORANGE); y += 9;
        print(str("site %dx%d m", pf.w, pf.h), x, y, CLR_WHITE); y += 7;
        print(str("%d m wide, seed %u", nlot2.width, nlot2.seed), x, y, CLR_WHITE); y += 9;
        print("open 16:00-01:00", x, y, CLR_LIGHT_GREY); y += 7;
        print("spirits behind it", x, y, CLR_LIGHT_GREY); y += 7;
        print("the family above", x, y, CLR_LIGHT_GREY); y += 7;
        y = SCREEN_H - 23;
        print("-= width SPC seed", x, y, CLR_DARK_GREY); y += 7;
        print("Q/E level TAB view", x, y, CLR_DARK_GREY);
    } else if (bkind == 23) {
        print("PARK", x, y, CLR_ORANGE); y += 9;
        print(str("site %dx%d m", pf.w, pf.h), x, y, CLR_WHITE); y += 7;
        print(str("seed %u", klot2.seed), x, y, CLR_WHITE); y += 9;
        print(str("%d gates, open 7-23", parkS.gates), x, y, CLR_LIGHT_GREY); y += 7;
        print(str("%d trees", parkS.trees), x, y, CLR_LIGHT_GREY); y += 7;
        print(str("%d benches", parkS.benches), x, y, CLR_LIGHT_GREY); y += 7;
        print("a tea house, a pond", x, y, CLR_LIGHT_GREY); y += 7;
        y = SCREEN_H - 23;
        print("-= width [] depth SPC", x, y, CLR_DARK_GREY); y += 7;
        print("Q/E level TAB view", x, y, CLR_DARK_GREY);
    } else if (bkind == 22) {
        print("HOSPITAL", x, y, CLR_ORANGE); y += 9;
        print(str("site %dx%d m", pf.w, pf.h), x, y, CLR_WHITE); y += 7;
        print(str("%d ward floors", hlot2.wards), x, y, CLR_WHITE); y += 7;
        print(str("seed %u", hlot2.seed), x, y, CLR_WHITE); y += 9;
        print(str("%d beds, %d wards", hosS.beds, hosS.wards), x, y, CLR_LIGHT_GREY); y += 7;
        print(str("%d theatres", hosS.theatres), x, y, CLR_LIGHT_GREY); y += 7;
        print(str("%d bed lifts", hosS.bedLifts), x, y, CLR_LIGHT_GREY); y += 7;
        y = SCREEN_H - 23;
        print("-= width [] wards SPC", x, y, CLR_DARK_GREY); y += 7;
        print("Q/E level TAB view", x, y, CLR_DARK_GREY);
    } else if (bkind == 21) {
        print("GP PRACTICE", x, y, CLR_ORANGE); y += 9;
        print(str("site %dx%d m", pf.w, pf.h), x, y, CLR_WHITE); y += 7;
        print(str("%d doctors, seed %u", glot.doctors, glot.seed), x, y, CLR_WHITE); y += 9;
        print(str("%d places waiting", gpS.places), x, y, CLR_LIGHT_GREY); y += 7;
        print("two routes apart", x, y, CLR_LIGHT_GREY); y += 7;
        print("+ a pharmacy", x, y, CLR_LIGHT_GREY); y += 7;
        y = SCREEN_H - 23;
        print("-= doctors SPC seed", x, y, CLR_DARK_GREY); y += 7;
        print("Q/E level TAB view", x, y, CLR_DARK_GREY);
    } else if (bkind == 20) {
        print("PRIMARY SCHOOL", x, y, CLR_ORANGE); y += 9;
        print(str("site %dx%d m", pf.w, pf.h), x, y, CLR_WHITE); y += 7;
        print(str("%d stream%s, seed %u", slot2.streams, slot2.streams > 1 ? "s" : "", slot2.seed), x, y, CLR_WHITE); y += 9;
        print(str("%d infants' rooms", schS.nurseries), x, y, CLR_LIGHT_GREY); y += 7;
        print(str("%d classrooms", schS.classes), x, y, CLR_LIGHT_GREY); y += 7;
        print(str("%d places", schS.pupils + schS.kleuters), x, y, CLR_LIGHT_GREY); y += 7;
        print("gate open 8-9", x, y, CLR_LIGHT_GREY); y += 7;
        y = SCREEN_H - 23;
        print("-= streams SPC seed", x, y, CLR_DARK_GREY); y += 7;
        print("Q/E level TAB view", x, y, CLR_DARK_GREY);
    } else if (bkind == 19) {
        print("OFFICE BLOCK", x, y, CLR_ORANGE); y += 9;
        print(str("site %dx%d m", pf.w, pf.h), x, y, CLR_WHITE); y += 7;
        print(str("%d floors, seed %u", olot.floors, olot.seed), x, y, CLR_WHITE); y += 9;
        print("after the GHG", x, y, CLR_LIGHT_GREY); y += 7;
        print(str("%d firms, %d desks", offS.firms, offS.desks), x, y, CLR_LIGHT_GREY); y += 7;
        print(str("canteen seats %d", offS.seats), x, y, CLR_LIGHT_GREY); y += 7;
        print("lorries drive in", x, y, CLR_LIGHT_GREY); y += 7;
        y = SCREEN_H - 23;
        print("-= width [] floors SPC", x, y, CLR_DARK_GREY); y += 7;
        print("Q/E level TAB view", x, y, CLR_DARK_GREY);
    } else if (bkind == 18) {
        print("FACTORY-KITCHEN", x, y, CLR_ORANGE); y += 9;
        print(str("site %dx%d m", pf.w, pf.h), x, y, CLR_WHITE); y += 7;
        print(str("seed %u", fklot.seed), x, y, CLR_WHITE); y += 9;
        print(str("%d hearth lines", fk_lines), x, y, CLR_LIGHT_GREY); y += 7;
        print(str("%d food stores", fkS.stores), x, y, CLR_LIGHT_GREY); y += 7;
        print(str("canteen seats %d", fkS.seats), x, y, CLR_LIGHT_GREY); y += 7;
        print("canteen open 11-20", x, y, CLR_LIGHT_GREY); y += 7;
        y = SCREEN_H - 23;
        print("-= width SPC seed", x, y, CLR_DARK_GREY); y += 7;
        print("Q/E level TAB view", x, y, CLR_DARK_GREY);
    } else if (bkind == 17) {
        print("MICRORAYON", x, y, CLR_ORANGE); y += 9;
        print(str("site %dx%d m", pf.w, pf.h), x, y, CLR_WHITE); y += 7;
        print(str("seed %u", rlot2.seed), x, y, CLR_WHITE); y += 9;
        print(str("3 blocks, %d flats", mr_flats), x, y, CLR_LIGHT_GREY); y += 7;
        print(str("kindergarten %d m", microS.worst[MR_KINDER]), x, y, CLR_LIGHT_GREY); y += 7;
        print(str("gastronom %d m", microS.worst[MR_SHOP]), x, y, CLR_LIGHT_GREY); y += 7;
        print(str("playground %d m", microS.worst[MR_PLAY]), x, y, CLR_LIGHT_GREY); y += 7;
        y = SCREEN_H - 23;
        print("-= sections SPC seed", x, y, CLR_DARK_GREY); y += 7;
        print("Q/E level TAB view", x, y, CLR_DARK_GREY);
    } else if (bkind == 16) {
        print("KHRUSHCHYOVKA", x, y, CLR_ORANGE); y += 9;
        print(str("site %dx%d m", pf.w, pf.h), x, y, CLR_WHITE); y += 7;
        print(str("%d floors, seed %u", hlot.floors, hlot.seed), x, y, CLR_WHITE); y += 9;
        print(str("%d sections", hlot.sections), x, y, CLR_LIGHT_GREY); y += 7;
        print(str("%d flats, no lift", khrS.flats), x, y, CLR_LIGHT_GREY); y += 7;
        print(str("%d through-living", khrS.throughLiving), x, y, CLR_LIGHT_GREY); y += 7;
        print("4 m panel grid", x, y, CLR_LIGHT_GREY); y += 7;
        y = SCREEN_H - 23;
        print("-= sect [] floors", x, y, CLR_DARK_GREY); y += 7;
        print("SPC seed Q/E TAB", x, y, CLR_DARK_GREY);
    } else if (bkind == 15) {
        print("DOM-KOMMUNA", x, y, CLR_ORANGE); y += 9;
        print(str("site %dx%d m", pf.w, pf.h), x, y, CLR_WHITE); y += 7;
        print(str("seed %u", nlot.seed), x, y, CLR_WHITE); y += 9;
        print(str("%d households", domS.households), x, y, CLR_LIGHT_GREY); y += 7;
        print(str("%d with no kitchen", domS.noKitchen), x, y, CLR_LIGHT_GREY); y += 7;
        print(str("%d people", domS.people), x, y, CLR_LIGHT_GREY); y += 7;
        print(str("canteen seats %d", domS.seats), x, y, CLR_LIGHT_GREY); y += 7;
        y = SCREEN_H - 23;
        print("-= length SPC seed", x, y, CLR_DARK_GREY); y += 7;
        print("Q/E level TAB view", x, y, CLR_DARK_GREY);
    } else if (bkind == 14) {
        print("KOMMUNALKA", x, y, CLR_ORANGE); y += 9;
        print(str("site %dx%d m", pf.w, pf.h), x, y, CLR_WHITE); y += 7;
        print(str("%d floors, seed %u", qlot.floors, qlot.seed), x, y, CLR_WHITE); y += 7;
        if (qlot.crowded) { print("CROWDED", x, y, CLR_ORANGE); y += 7; }
        y += 2;
        print(str("%d families", kommS.families), x, y, CLR_LIGHT_GREY); y += 7;
        print(str("%d people", kommS.people), x, y, CLR_LIGHT_GREY); y += 7;
        print("shared on each floor:", x, y, CLR_LIGHT_GREY); y += 7;
        print("kitchen, bath, wc", x, y, CLR_LIGHT_GREY); y += 7;
        y = SCREEN_H - 23;
        print("M crowd [] floors -=", x, y, CLR_DARK_GREY); y += 7;
        print("SPC seed Q/E TAB", x, y, CLR_DARK_GREY);
    } else if (bkind == 13) {
        print("BRUTALIST SLAB", x, y, CLR_ORANGE); y += 9;
        print(str("site %dx%d m", pf.w, pf.h), x, y, CLR_WHITE); y += 7;
        print(str("seed %u, %d bands", ulot.seed, ulot.bands), x, y, CLR_WHITE); y += 9;
        print(str("%d duplex flats", uniS.flats), x, y, CLR_LIGHT_GREY); y += 7;
        print(str("%d shops, floor %d", uniS.shops, uni_zStreet), x, y, CLR_LIGHT_GREY); y += 7;
        print(str("roof terrace: floor %d", uni_zRoof), x, y, CLR_LIGHT_GREY); y += 7;
        y = SCREEN_H - 23;
        print("[] bands -= length", x, y, CLR_DARK_GREY); y += 7;
        print("SPC seed Q/E TAB", x, y, CLR_DARK_GREY);
    } else if (bkind == 12) {
        print("CASTLE", x, y, CLR_ORANGE); y += 9;
        print(str("site %dx%d m", pf.w, pf.h), x, y, CLR_WHITE); y += 7;
        print(str("seed %u (%s)", xlot.seed, xlot.keep ? "keep" : "water"), x, y, CLR_WHITE); y += 9;
        print(str("%d people, %d beds", castS.people, castS.beds), x, y, CLR_LIGHT_GREY); y += 7;
        print(str("hall seats %d", castS.seats), x, y, CLR_LIGHT_GREY); y += 7;
        print(str("wall walk %d m", castS.walkCells), x, y, CLR_LIGHT_GREY); y += 7;
        y = SCREEN_H - 23;
        print("M keep []-= size", x, y, CLR_DARK_GREY); y += 7;
        print("SPC seed Q/E TAB", x, y, CLR_DARK_GREY);
    } else if (bkind == 11) {
        print("SHOPPING MALL", x, y, CLR_ORANGE); y += 9;
        print(str("site %dx%d m", pf.w, pf.h), x, y, CLR_WHITE); y += 7;
        print(str("seed %u", wlot.seed), x, y, CLR_WHITE); y += 9;
        print(str("%d shops + anchor", mallS.tenants - 1), x, y, CLR_LIGHT_GREY); y += 7;
        print(str("food court %d seats", mall_seats), x, y, CLR_LIGHT_GREY); y += 7;
        print("mall open 9-21", x, y, CLR_LIGHT_GREY); y += 7;
        print("shops 10-18", x, y, CLR_LIGHT_GREY); y += 7;
        print("food stalls 11-20", x, y, CLR_LIGHT_GREY); y += 7;
        y = SCREEN_H - 23;
        print("-= width K L-shape SPC", x, y, CLR_DARK_GREY); y += 7;
        print("Q/E level TAB view", x, y, CLR_DARK_GREY);
    } else if (bkind == 10) {
        print("STATION", x, y, CLR_ORANGE); y += 9;
        print(str("site %dx%d m", pf.w, pf.h), x, y, CLR_WHITE); y += 7;
        print(str("seed %u", tlot.seed), x, y, CLR_WHITE); y += 7;
        print(str("%d tracks, %s", tlot.tracks, tlot.gated ? "gated" : "open"), x, y, CLR_WHITE); y += 9;
        print(str("%d platforms", stn.platforms), x, y, CLR_LIGHT_GREY); y += 7;
        print(str("%d navkit stops", stn.stops), x, y, stn.stops > 64 ? CLR_ORANGE : CLR_LIGHT_GREY); y += 7;
        print("hall open 05-01", x, y, CLR_LIGHT_GREY); y += 7;
        y = SCREEN_H - 23;
        print("[] tracks M gates", x, y, CLR_DARK_GREY); y += 7;
        print("-= width SPC seed", x, y, CLR_DARK_GREY); y += 7;
        print("Q/E level TAB view", x, y, CLR_DARK_GREY);
    } else if (bkind == 9) {
        print("PRISON", x, y, CLR_ORANGE); y += 9;
        print(str("site %dx%d m", pf.w, pf.h), x, y, CLR_WHITE); y += 7;
        print(str("seed %u", plot2.seed), x, y, CLR_WHITE); y += 7;
        print("visits 13:00-17:00", x, y, CLR_WHITE); y += 9;
        print(str("%d cells: %d men", prisn.inmates[1] + prisn.inmates[2], prisn.inmates[1]), x, y, CLR_LIGHT_GREY); y += 7;
        print(str("        %d women", prisn.inmates[2]), x, y, CLR_LIGHT_GREY); y += 7;
        y = SCREEN_H - 23;
        print("SPC seed  -= width", x, y, CLR_DARK_GREY); y += 7;
        print("TAB: try 'access'", x, y, CLR_DARK_GREY); y += 7;
        print("L legend", x, y, CLR_DARK_GREY);
    } else if (bkind == 8) {
        print("NIGHT SHELTER", x, y, CLR_ORANGE); y += 9;
        print(str("lot %dx%d m", slot.width, slot.depth), x, y, CLR_WHITE); y += 7;
        print(str("seed %u", slot.seed), x, y, CLR_WHITE); y += 7;
        print("open 17:00-09:00", x, y, CLR_WHITE); y += 9;
        print(str("%d beds: %d men", shelt.beds[1] + shelt.beds[2], shelt.beds[1]), x, y, CLR_LIGHT_GREY); y += 7;
        print(str("        %d women", shelt.beds[2]), x, y, CLR_LIGHT_GREY); y += 7;
        print(str("%d dining seats", access.seats), x, y, CLR_LIGHT_GREY); y += 7;
        y = SCREEN_H - 23;
        print("SPC seed  Q/E level", x, y, CLR_DARK_GREY); y += 7;
        print("-= width [] depth", x, y, CLR_DARK_GREY); y += 7;
        print("TAB view  L legend", x, y, CLR_DARK_GREY);
    } else if (bkind == 7) {
        static const char *CMIX[] = { "mostly tents", "mixed", "caravans" };
        print("CAMPING", x, y, CLR_ORANGE); y += 9;
        print(str("field %dx%d m", pf.w, pf.h), x, y, CLR_WHITE); y += 7;
        print(str("seed %u", klot.seed), x, y, CLR_WHITE); y += 7;
        print(str("mix: %s", CMIX[klot.mix]), x, y, CLR_WHITE); y += 9;
        int k3[3] = { 0 }, people = 0;
        for (int i = 0; i < camp_npitch; i++) { k3[camp_pitch[i].kind]++; people += pf.unitPeople[camp_pitch[i].unit]; }
        print(str("%d pitches, %d campers", camp_npitch, people), x, y, CLR_LIGHT_GREY); y += 7;
        print(str("%d tents %d caravans", k3[0], k3[1]), x, y, CLR_LIGHT_GREY); y += 7;
        print(str("%d mobile homes", k3[2]), x, y, CLR_LIGHT_GREY); y += 7;
        print(str("%d sanitary blocks", camp_nsan), x, y, CLR_LIGHT_GREY); y += 7;
        y = SCREEN_H - 23;
        print("M mix  SPC seed", x, y, CLR_DARK_GREY); y += 7;
        print("-= width [] bands", x, y, CLR_DARK_GREY); y += 7;
        print("TAB view  L legend", x, y, CLR_DARK_GREY);
    } else if (bkind == 6) {
        print("GARMENT ATELIER", x, y, CLR_ORANGE); y += 9;
        print(alot.sweat ? "a SWEATSHOP" : "legal", x, y, alot.sweat ? CLR_RED : CLR_MEDIUM_GREEN); y += 7;
        print(str("lot %dx%d m", alot.width, alot.depth), x, y, CLR_WHITE); y += 7;
        print(str("seed %u", alot.seed), x, y, CLR_WHITE); y += 9;
        print(str("%d sewing machines", atl_machines), x, y, CLR_LIGHT_GREY); y += 7;
        print(str("%d workers", norms.workers), x, y, CLR_LIGHT_GREY); y += 7;
        y = SCREEN_H - 23;
        print("M legal/sweatshop", x, y, CLR_DARK_GREY); y += 7;
        print("-= width [] depth", x, y, CLR_DARK_GREY); y += 7;
        print("Q/E level SPC seed", x, y, CLR_DARK_GREY);
    } else if (bkind == 5) {
        print("FACTORY", x, y, CLR_ORANGE); y += 9;
        print(str("lot %dx%d m", pf.w, pf.h), x, y, CLR_WHITE); y += 7;
        print(str("seed %u", flot.seed), x, y, CLR_WHITE); y += 7;
        print(str("makes: %s", prod_name(flot.product)), x, y, CLR_WHITE); y += 9;
        for (int i = 0; i < pf.nworks && y < SCREEN_H - 30; i++) {
            const NkRecipe *R = nk_recipe(pf.works[i].type, pf.works[i].recipe);
            if (i == 0 && R) { print(str("%s in", nk_item_name(R->in)), x, y, CLR_LIGHT_GREY); y += 7; }
            print(str("> %s", nk_ws_name(pf.works[i].type)), x, y, nb_works_runs[i] ? CLR_MEDIUM_GREEN : CLR_RED); y += 7;
        }
        if (flow.finalItem) { print(str("%s out", nk_item_name(flow.finalItem)), x, y, CLR_LIGHT_GREY); y += 7; }
        y = SCREEN_H - 23;
        print("B kind  M product", x, y, CLR_DARK_GREY); y += 7;
        print("-= width [] depth", x, y, CLR_DARK_GREY); y += 7;
        print("SPC seed TAB view", x, y, CLR_DARK_GREY);
    } else if (bkind == 4) {
        print("CAFE", x, y, CLR_ORANGE); y += 9;
        print(str("lot %d m wide, %d neighbours", row_lots[0].x1 - row_lots[0].x0 + 1, row_nlots - 1), x, y, CLR_WHITE); y += 7;
        print(str("seed %u", clot.seed), x, y, CLR_WHITE); y += 9;
        print(str("%d guest seats", access.seats), x, y, CLR_LIGHT_GREY); y += 7;
        print(str("%d guest toilets", access.guestWcs), x, y, CLR_LIGHT_GREY); y += 7;
        print(str("owner: %s (%d)", hh_name(row_lots[0].household), row_lots[0].people), x, y, CLR_LIGHT_GREY); y += 7;
        print("lives upstairs", x, y, CLR_LIGHT_GREY); y += 7;
        y = SCREEN_H - 23;
        print("B kind  SPC seed", x, y, CLR_DARK_GREY); y += 7;
        print("[] neighbours", x, y, CLR_DARK_GREY); y += 7;
        print("Q/E level TAB view", x, y, CLR_DARK_GREY);
    } else if (bkind == 3) {
        print("PORTIEKFLAT", x, y, CLR_ORANGE); y += 9;
        print(str("%d stairwells, %dx%d m", port_n, pf.w, pf.h), x, y, CLR_WHITE); y += 7;
        print(str("seed %u", plot.seed), x, y, CLR_WHITE); y += 7;
        print(str("%d storeys, no lift", plot.floors), x, y, CLR_WHITE); y += 7;
        print(str("mix: %s", MIX[plot.mix]), x, y, CLR_WHITE); y += 9;
        int hh[HH_COUNT] = { 0 };
        for (int i = 0; i < gal_nunits; i++) hh[gal_units[i].household]++;
        print(str("%d flats", gal_nunits), x, y, CLR_LIGHT_GREY); y += 7;
        print(str("%d single %d couple", hh[HH_SINGLE], hh[HH_COUPLE]), x, y, CLR_LIGHT_GREY); y += 7;
        print(str("%d elderly %d family", hh[HH_ELDERLY], hh[HH_FAMILY]), x, y, CLR_LIGHT_GREY); y += 7;
        y = SCREEN_H - 23;
        print("B kind  SPC seed", x, y, CLR_DARK_GREY); y += 7;
        print("[] storeys -= stairs", x, y, CLR_DARK_GREY); y += 7;
        print("M mix  TAB view", x, y, CLR_DARK_GREY);
    } else if (bkind == 2) {
        print("SUPERMARKET", x, y, CLR_ORANGE); y += 9;
        print(str("lot %dx%d m", pf.w, pf.h), x, y, CLR_WHITE); y += 7;
        print(str("seed %u", mlot.seed), x, y, CLR_WHITE); y += 7;
        print(str("entrance %s", mlot.entranceRight ? "right" : "left"), x, y, CLR_WHITE); y += 9;
        print(str("%d checkouts", market_checkouts), x, y, CLR_LIGHT_GREY); y += 7;
        print(str("%d shelf gondolas", market_gondolas), x, y, CLR_LIGHT_GREY); y += 7;
        print(str("%d stock piles", pf.npile), x, y, CLR_LIGHT_GREY); y += 7;
        y = SCREEN_H - 23;
        print("B kind  SPC seed", x, y, CLR_DARK_GREY); y += 7;
        print("-= width [] depth", x, y, CLR_DARK_GREY); y += 7;
        print("R entrance TAB view", x, y, CLR_DARK_GREY);
    } else if (bkind == 1) {
        print("STREET ROW", x, y, CLR_ORANGE); y += 9;
        if (rlot.corner) { print(str("corner %dx%d m", pf.w, pf.h), x, y, CLR_WHITE); y += 7; }
        else { print(str("%d lots, %dx%d m", row_nlots, pf.w, pf.h), x, y, CLR_WHITE); y += 7; }
        print(str("seed %u", rlot.seed), x, y, CLR_WHITE); y += 7;
        print(str("mix: %s", RMIX[rlot.mix]), x, y, CLR_WHITE); y += 9;
        if (rlot.corner) { print(str("%d lots south", row_corner_a), x, y, CLR_LIGHT_GREY); y += 7; print(str("%d lots east", row_corner_b), x, y, CLR_LIGHT_GREY); y += 7; }
        else for (int i = 0; i < row_nlots && y < SCREEN_H - 30; i++) {
            RowLotInfo *L = &row_lots[i];
            print(str("%d %s", L->unit, L->kind == LOT_SHOP ? shop_name(L->shop) : "house"), x, y, L->kind == LOT_SHOP ? CLR_LIME_GREEN : CLR_LIGHT_GREY);
            print(str("%d", L->people), x + 82, y, CLR_DARK_GREY); y += 7;
        }
        y = SCREEN_H - 23;
        print("B kind  SPC seed", x, y, CLR_DARK_GREY); y += 7;
        print("[] lots M mix C corner", x, y, CLR_DARK_GREY); y += 7;
        print("Q/E level TAB view", x, y, CLR_DARK_GREY);
    } else {
    print("GALERIJFLAT", x, y, CLR_ORANGE); y += 9;
    print(str("lot %dx%d m", lot.lotW, lot.lotH), x, y, CLR_WHITE); y += 7;
    print(str("seed %u", lot.seed), x, y, CLR_WHITE); y += 7;
    print(str("%d floors + plinth", lot.floors), x, y, CLR_WHITE); y += 7;
    print(str("mix: %s", MIX[lot.mix]), x, y, CLR_WHITE); y += 7;
    print(str("core: %s", lot.towerRight ? "right" : "left"), x, y, CLR_WHITE); y += 7;
    int b1 = 0, b2 = 0, b3 = 0; int hh[HH_COUNT] = { 0 };
    for (int i = 0; i < gal_nunits; i++) { int b = gal_units[i].beds; b1 += b == 1; b2 += b == 2; b3 += b == 3; hh[gal_units[i].household]++; }
    print(str("%d flats", gal_nunits), x, y, CLR_LIGHT_GREY); y += 7;
    print(str("%d/%d/%d 1/2/3-bed", b1, b2, b3), x, y, CLR_LIGHT_GREY); y += 7;
    print(str("%d single %d couple", hh[HH_SINGLE], hh[HH_COUPLE]), x, y, CLR_LIGHT_GREY); y += 7;
    print(str("%d elderly %d family", hh[HH_ELDERLY], hh[HH_FAMILY]), x, y, CLR_LIGHT_GREY); y += 7;
    print(str("%d storage boxes", pf.npile), x, y, CLR_LIGHT_GREY); y += 9;
    print("Q/E level SPC seed", x, y, CLR_DARK_GREY); y += 7;
    print("[] floors -= width", x, y, CLR_DARK_GREY); y += 7;
    print("M mix R core B kind", x, y, CLR_DARK_GREY);
    }
}

void draw(void) { bn_draw(); }
