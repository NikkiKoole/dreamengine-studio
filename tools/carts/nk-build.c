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

#define TB   42     // the top bar: two rows of building-kind icons, what you are looking at
#define BAR_ROW 18 // icons a row
#define MAPH 176   // the map runs from TB down to here
static Prefab pf;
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
static NbScore score;
static NbHomeScore homes;
static NbAccessScore access;
static NbFlowScore flow;
static NbNormScore norms;
static NbCampScore camps;
static NbShelterScore shelt;
static NbPrisonScore prisn;
static NbStationScore stn;
static NbMallScore mallS;
static NbCastleScore castS;
static NbUniteScore uniS;
static NbKommScore kommS;
static NbDomScore domS;
static NbKhrScore khrS;
static NbMicroScore microS;
static NbFkScore fkS;
static NbOfficeScore offS;
static NbSchoolScore schS;
static NbGpScore gpS;
static NbHospScore hosS;
static NbParkScore parkS;
static NbNightScore nightS;
static NbRestScore restS;
static NbBrownScore brownS;
static NbVillaScore villaS;
static NbPoliceScore polS;
static NbBarScore barS;
static NbCoffeeScore cofS;
static NbPublicScore pubS;
static NbCasinoScore casS;
static int pzSleep[PZ_COUNT], pzHide[PZ_COUNT];
static int vacancy = 0;     // V: the building as it is, vacant, broken into, squatted, anti-kraak (squat.h)
static NbSquatScore sqS;
static int backSeen = -1;   // the coffeeshop's back door at night: overlooked by a lit window?
static NbDarkScore darkS;   // the second reading: the building at night
static int level = 1, overlay = 0, zoom = 0, legend = 1;
static float panX = 0, panY = 0;
static int seedsTried, seedsBuggy, seedsWorst;
static const char *OVL[] = { "plan", "navkit verdict", "navkit rooms", "reach", "access", "night" };
#define NOVL 6

static char genome[256];   // what the seed chose for the building on show (the sweep overwrites nb_genome)
static void rebuild(void) {
    nb_gen_reset();
    if (bkind == 0) gal_build(&pf, &lot); else if (bkind == 1) { if (rlot.corner) row_corner_build(&pf, &rlot); else row_build(&pf, &rlot); } else if (bkind == 2) market_build(&pf, &mlot); else if (bkind == 3) port_build(&pf, &plot); else if (bkind == 4) row_build(&pf, &clot); else if (bkind == 5) factory_build(&pf, &flot); else if (bkind == 6) atelier_build(&pf, &alot); else if (bkind == 7) camping_build(&pf, &klot); else if (bkind == 8) shelter_build(&pf, &slot); else if (bkind == 9) prison_build(&pf, &plot2); else if (bkind == 10) station_build(&pf, &tlot); else if (bkind == 11) { if (wlot.lshape) mall_l_build(&pf, &wlot); else mall_build(&pf, &wlot); } else if (bkind == 12) castle_build(&pf, &xlot); else if (bkind == 13) unite_build(&pf, &ulot); else if (bkind == 14) komm_build(&pf, &qlot); else if (bkind == 15) nark_build(&pf, &nlot); else if (bkind == 16) khr_build(&pf, &hlot); else if (bkind == 17) mr_build(&pf, &rlot2); else if (bkind == 18) fk_build(&pf, &fklot); else if (bkind == 19) office_build(&pf, &olot); else if (bkind == 20) school_build(&pf, &slot2); else if (bkind == 21) gp_build(&pf, &glot); else if (bkind == 22) hosp_build(&pf, &hlot2); else if (bkind == 23) park_build(&pf, &klot2); else if (bkind == 24) night_build(&pf, &nlot2); else if (bkind == 27) brown_build(&pf, &blot2); else if (bkind == 28) villa_build(&pf, &vlot2); else if (bkind == 29) police_build(&pf, &polot); else if (bkind == 30) prison_build(&pf, &klot3); else if (bkind == 31) bar_build(&pf, &barlot); else if (bkind == 32) bar_build(&pf, &clublot); else if (bkind == 33) coffee_build(&pf, &coflot); else if (bkind == 34) public_build(&pf, &publot); else if (bkind == 35) casino_build(&pf, &caslot); else rest_build(&pf, bkind == 26 ? &rlotX : &rlotP);
    nb_vacate(&pf, vacancy);
    sqS = nb_squat(&pf);
    snprintf(genome, sizeof genome, "%s", nb_genome);
    score = nb_judge(&pf);
    homes = nb_homes(&pf);
    access = nb_access(&pf);
    flow = nb_flow(&pf);
    norms = nb_norms(&pf);
    camps = nb_camp(&pf);
    shelt = nb_shelter(&pf);
    prisn = nb_prison(&pf);
    stn = nb_station(&pf);
    mallS = nb_mall(&pf);
    castS = nb_castle(&pf);
    uniS = nb_unite(&pf);
    kommS = nb_kommunalka(&pf);
    domS = nb_domkommuna(&pf);
    khrS = nb_khrushch(&pf, bkind == 16 ? kh_axis0 : -1);
    microS = nb_microrayon(&pf);
    fkS = nb_fkitchen(&pf);
    offS = nb_office(&pf);
    schS = nb_school(&pf);
    gpS = nb_gp(&pf);
    hosS = nb_hospital(&pf);
    parkS = nb_park(&pf);
    nightS = nb_nightshop(&pf);
    restS = nb_restaurant(&pf);
    brownS = nb_brownstone(&pf);
    villaS = nb_villa(&pf);
    polS = nb_police(&pf);
    barS = nb_bar(&pf);
    cofS = nb_coffeeshop(&pf);
    casS = nb_casino(&pf);
    pubS = nb_public(&pf);   // (it reads the night itself: run before the dark map the cart draws)
    darkS = nb_dark(&pf);
    if (pubS.places) pu_tally(&pf, pzSleep, pzHide);
    backSeen = -1;   // the coffeeshop's back door: the alley cell outside its stockroom's street-less door
    if (cofS.shops) for (int y = 0; y < pf.h; y++) for (int x = 0; x < pf.w; x++) { if (pf.c[0][y][x].cell != NK_CELL_DOOR) continue;
        int st = 0, out = -1; static const int dx[] = { 1, -1, 0, 0 }, dy[] = { 0, 0, 1, -1 };
        for (int d = 0; d < 4; d++) { int nx = x + dx[d], ny = y + dy[d]; if (!pf_in(&pf, nx, ny, 0)) continue; int r = pf.c[0][ny][nx].room;
            if (r && pf.room[r].kind == RK_STOCK) st = 1; if (!r && pf.c[0][ny][nx].cell == NK_CELL_AIR) out = ny * NB_W + nx; }
        if (st && out >= 0) backSeen = (nb_darkmap[0][out / NB_W][out % NB_W] & DK_WATCHED) != 0; }
    nb_wishlist(&pf);
    nb_wish_caps(&pf);
    if (level >= pf.d) level = pf.d - 1;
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
        NbScore sc = nb_judge(&tmp);
        NbHomeScore hs = nb_homes(&tmp);
        NbAccessScore as = nb_access(&tmp);
        NbFlowScore fs = nb_flow(&tmp);
        int fail = sc.bug || sc.unitsReach < sc.units || sc.unitsStairs < sc.units || as.strangerRooms || as.groupLeaks || as.neighbourRooms || as.unitsHome < as.units;
        for (int c = 0; c < HC_COUNT; c++) fail |= hs.can[c] < hs.flats;
        for (int c = 0; c < SC_COUNT; c++) if (c != SC_STAFF) fail |= as.can[c] < as.need[c];   // staff welfare is a norm, not a bug
        for (int c = 0; c < FC_COUNT; c++) fail |= fs.can[c] < fs.need[c];
        if (bkind == 5) fail |= fac_routeFail > 0;
        if (bkind == 18) fail |= fk_routeFail > 0;
        if (!(bkind == 6 && alot.sweat) && !(bkind == 14 && qlot.crowded) && !(bkind == 34 && publot.mode == 0)) {   // a broken norm is a failure too, except in a deliberate sweatshop, crowded kommunalka or the street as built
            NbNormScore ns = nb_norms(&tmp); NbCampScore cs = nb_camp(&tmp); NbShelterScore ss = nb_shelter(&tmp);
            for (int c = 0; c < SH_COUNT; c++) fail |= ss.can[c] < ss.need[c];
            NbPrisonScore ps = nb_prison(&tmp); for (int c = 0; c < PR_COUNT; c++) fail |= ps.can[c] < ps.need[c];
            NbStationScore ts = nb_station(&tmp); for (int c = 0; c < ST_COUNT; c++) fail |= ts.can[c] < ts.need[c];
            NbMallScore ms = nb_mall(&tmp); for (int c = 0; c < ML_COUNT; c++) fail |= ms.can[c] < ms.need[c];
            NbCastleScore xs = nb_castle(&tmp); for (int c = 0; c < CS_COUNT; c++) fail |= xs.can[c] < xs.need[c];
            NbUniteScore us = nb_unite(&tmp); for (int c = 0; c < UN_COUNT; c++) fail |= us.can[c] < us.need[c];
            NbKommScore ks = nb_kommunalka(&tmp); for (int c = 0; c < KM_COUNT; c++) fail |= ks.can[c] < ks.need[c];
            NbDomScore ds = nb_domkommuna(&tmp); for (int c = 0; c < DK_COUNT; c++) fail |= ds.can[c] < ds.need[c];
            NbKhrScore hs = nb_khrushch(&tmp, bkind == 16 ? kh_axis0 : -1); for (int c = 0; c < KN_COUNT; c++) fail |= hs.can[c] < hs.need[c];
            NbMicroScore mrs = nb_microrayon(&tmp); for (int c = 0; c < MR_COUNT; c++) fail |= mrs.can[c] < mrs.need[c];
            NbFkScore fks = nb_fkitchen(&tmp); for (int c = 0; c < FKN_COUNT; c++) fail |= fks.can[c] < fks.need[c];
            NbOfficeScore ofs = nb_office(&tmp); for (int c = 0; c < OF_COUNT; c++) fail |= ofs.can[c] < ofs.need[c];
            NbSchoolScore scs = nb_school(&tmp); for (int c = 0; c < SN_COUNT; c++) fail |= scs.can[c] < scs.need[c];
            NbGpScore gps = nb_gp(&tmp); for (int c = 0; c < GP_COUNT; c++) fail |= gps.can[c] < gps.need[c];
            NbHospScore hss = nb_hospital(&tmp); for (int c = 0; c < HN_COUNT; c++) fail |= hss.can[c] < hss.need[c];
            NbParkScore pks = nb_park(&tmp); for (int c = 0; c < PK_COUNT; c++) fail |= pks.can[c] < pks.need[c];
            NbNightScore nns = nb_nightshop(&tmp); for (int c = 0; c < NN_COUNT; c++) fail |= nns.can[c] < nns.need[c];
            NbRestScore rss = nb_restaurant(&tmp); for (int c = 0; c < RN_COUNT; c++) fail |= rss.can[c] < rss.need[c];
            NbBrownScore bns = nb_brownstone(&tmp); for (int c = 0; c < BN_COUNT; c++) fail |= bns.can[c] < bns.need[c];
            NbVillaScore vns = nb_villa(&tmp); for (int c = 0; c < VN_COUNT; c++) fail |= vns.can[c] < vns.need[c];
            NbPoliceScore pos = nb_police(&tmp); for (int c = 0; c < PO_COUNT; c++) fail |= pos.can[c] < pos.need[c];
            NbBarScore brs = nb_bar(&tmp); for (int c = 0; c < BR_COUNT; c++) fail |= brs.can[c] < brs.need[c];
            NbCoffeeScore cfs = nb_coffeeshop(&tmp); for (int c = 0; c < CF_COUNT; c++) fail |= cfs.can[c] < cfs.need[c];
            NbPublicScore pus = nb_public(&tmp); for (int c = 0; c < PU_COUNT; c++) fail |= pus.can[c] < pus.need[c];
            NbCasinoScore cas = nb_casino(&tmp); for (int c = 0; c < CN_COUNT; c++) fail |= cas.can[c] < cas.need[c];
            for (int c = 0; c < NC_COUNT; c++) fail |= ns.can[c] < ns.need[c];
            for (int c = 0; c < CC_COUNT; c++) fail |= cs.can[c] < cs.need[c];
            fail |= as.can[SC_STAFF] < as.need[SC_STAFF];
        }
        if (fail) { seedsBuggy++; if (!seedsWorst) seedsWorst = 1000 + s; }
        if (now() - t0 > 0.15f) { seedsTried = s; break; }
    }
}

void init(void) { colorkey(0); rebuild(); sweep(); rebuild(); }   // index 0 = transparent for the icons
static int wantKind = -1;   // set by a top-bar click in draw(), applied in update()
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
    if (keyp(KEY_TAB)) overlay = (overlay + 1) % NOVL;
    if (keyp('L')) legend ^= 1;
    float wh = mouse_wheel();
    if ((wh > 0 || keyp('Z')) && zoom < 8) zoom++;
    if ((wh < 0 || keyp('X')) && zoom > -3) zoom--;
    static int lmx, lmy;
    if (mouse_down(1)) { panX += mouse_x() - lmx; panY += mouse_y() - lmy; }
    lmx = mouse_x(); lmy = mouse_y();
    if (changed || lotChanged) rebuild();
    if (lotChanged) { sweep(); rebuild(); }
#ifdef DE_TRACE
    watch("rooms", "%d", score.rooms); watch("ok", "%d", score.ok); watch("gap", "%d", score.gap);
    watch("bug", "%d", score.bug); watch("stairs", "%d", score.unitsStairs); watch("units", "%d/%d", score.unitsReach, score.units);
    watch("buggySeeds", "%d/%d", seedsBuggy, seedsTried); watch("misfit", "%d", gal_misfit);
    for (int c = 0; c < HC_COUNT; c++) watch(hc_name(c), "%d/%d", homes.can[c], homes.flats);
    for (int c = 0; c < FC_COUNT; c++) if (flow.need[c]) watch(fc_name(c), "%d/%d", flow.can[c], flow.need[c]);
    for (int c = 0; c < NC_COUNT; c++) if (norms.need[c]) watch(nc_name(c), "%d/%d", norms.can[c], norms.need[c]);
    for (int c = 0; c < CC_COUNT; c++) if (camps.need[c]) watch(cc_name(c), "%d/%d", camps.can[c], camps.need[c]);
    for (int c = 0; c < SH_COUNT; c++) if (shelt.need[c]) watch(sh_name(c), "%d/%d", shelt.can[c], shelt.need[c]);
    for (int c = 0; c < PR_COUNT; c++) if (prisn.need[c]) watch(pr_name(c), "%d/%d", prisn.can[c], prisn.need[c]);
    for (int c = 0; c < PO_COUNT; c++) if (polS.need[c]) watch(po_name(c), "%d/%d", polS.can[c], polS.need[c]);
    for (int c = 0; c < BR_COUNT; c++) if (barS.need[c]) watch(br_name(c), "%d/%d", barS.can[c], barS.need[c]);
    for (int c = 0; c < CF_COUNT; c++) if (cofS.need[c]) watch(cf_name(c), "%d/%d", cofS.can[c], cofS.need[c]);
    for (int c = 0; c < PU_COUNT; c++) if (pubS.need[c]) watch(pu_name(c), "%d/%d", pubS.can[c], pubS.need[c]);
    for (int c = 0; c < CN_COUNT; c++) if (casS.need[c]) watch(cn_name(c), "%d/%d", casS.can[c], casS.need[c]);
    for (int c = 0; c < ST_COUNT; c++) if (stn.need[c]) watch(st_name(c), "%d/%d", stn.can[c], stn.need[c]);
    watch("stranger", "%d", access.strangerRooms); watch("group", "%d", access.groupLeaks); watch("neighbour", "%d", access.neighbourRooms); watch("home", "%d/%d", access.unitsHome, access.units);
    for (int c = 0; c < SC_COUNT; c++) if (access.need[c]) watch(sc_name(c), "%d/%d", access.can[c], access.need[c]);
#endif
}

// ---------- drawing ----------
static int cs, ox, oy;
static int room_tint(int kind) {
    switch (kind) {
    case RK_LIVING: return CLR_LIGHT_PEACH; case RK_KITCHEN: return CLR_LIGHT_YELLOW; case RK_BEDROOM: return CLR_PEACH;
    case RK_BATH: case RK_WC: return CLR_BLUE; case RK_HALL: return CLR_MEDIUM_GREY; case RK_STORAGE: return CLR_INDIGO;
    case RK_BIKES: return CLR_MAUVE; case RK_LOBBY: return CLR_LIGHT_GREY; case RK_GALLERY: case RK_BALCONY: return CLR_WHITE;
    case RK_ROOF: return CLR_DARK_GREY; case RK_SHOP: return CLR_LIME_GREEN; case RK_STOCK: return CLR_MAUVE;
    case RK_BAKEHOUSE: return CLR_ORANGE; case RK_GARDEN: return CLR_MEDIUM_GREEN;
    case RK_STAFF: case RK_OFFICE: case RK_PROKITCHEN: return CLR_LIGHT_YELLOW;
    case RK_CAFE: case RK_TERRACE: return CLR_LIME_GREEN; case RK_TOILETS: return CLR_BLUE;
    case RK_WORKHALL: case RK_SEWING: case RK_CUTTING: return CLR_DARK_PEACH;
    case RK_PITCH: return CLR_MEDIUM_GREEN; case RK_CARAVAN: return CLR_LIGHT_PEACH; case RK_SANITARY: return CLR_BLUE;
    case RK_DORM: return CLR_PEACH; case RK_DINING: return CLR_LIME_GREEN;
    case RK_CELL: return CLR_PEACH; case RK_DAYROOM: case RK_VISIT: return CLR_LIME_GREEN; case RK_SLUIS: return CLR_DARK_PURPLE;
    case RK_CONTROL: return CLR_LIGHT_YELLOW; case RK_FIELD: return CLR_MEDIUM_GREEN; case RK_YARD: return CLR_MEDIUM_GREY;
    case RK_CONCOURSE: return CLR_LIGHT_YELLOW; case RK_PLATFORM: return CLR_LIGHT_GREY; case RK_BRIDGE: return CLR_WHITE; case RK_TICKETS: return CLR_INDIGO; case RK_ARCADE: return CLR_LIGHT_YELLOW; case RK_GREATHALL: return CLR_LIME_GREEN; case RK_TOWER: case RK_GATEHOUSE: return CLR_MEDIUM_GREY; case RK_WALLWALK: return CLR_LIGHT_GREY; case RK_CHAPEL: return CLR_PINK; case RK_STABLE: return CLR_BROWN; case RK_GUARD: return CLR_LIGHT_YELLOW; case RK_STREET: return CLR_LIGHT_YELLOW; case RK_NURSERY: return CLR_PINK; case RK_GYM: return CLR_MEDIUM_GREEN; case RK_LAUNDRY: return CLR_BLUE; case RK_LIBRARY: return CLR_INDIGO; case RK_PLAYGROUND: return CLR_LIGHT_PEACH; case RK_SERVICE: case RK_DOCK: return CLR_MEDIUM_GREY; case RK_CHANGING: return CLR_LIGHT_YELLOW; case RK_BUREAU: return CLR_LIGHT_YELLOW; case RK_SHOWROOM: return CLR_LIME_GREEN; case RK_CLASSROOM: return CLR_LIGHT_PEACH; case RK_CONSULT: return CLR_LIGHT_YELLOW; case RK_EXAM: return CLR_PINK; case RK_WAITING: return CLR_LIME_GREEN; case RK_WARD: return CLR_LIGHT_PEACH; case RK_THEATRE: return CLR_TRUE_BLUE; case RK_SLUICE: return CLR_MAUVE; case RK_TRANSFER: return CLR_DARK_PURPLE; case RK_RECOVERY: return CLR_PINK; case RK_FOYER: return CLR_LIGHT_YELLOW; case RK_LAWN: return CLR_MEDIUM_GREEN; case RK_PATH: return CLR_LIGHT_PEACH; case RK_POND: return CLR_BLUE; case RK_CLOAK: return CLR_MAUVE; case RK_COLD: return CLR_BLUE; case RK_STOOP: return CLR_BROWN; case RK_FIREESC: return CLR_DARK_GREY; case RK_GARAGE: return CLR_MEDIUM_GREY; case RK_STUDY: return CLR_LIGHT_YELLOW; default: return CLR_LIGHT_GREY;
    }
}
// access view: who may be here. public = green, the building's common parts = grey, a household's
// rooms = one colour per household; doors: open = orange, a household's key = red, the building key =
// purple, public in opening hours = yellow
static int unit_col(int u) { static const int c[] = { CLR_PEACH, CLR_BLUE, CLR_PINK, CLR_LIGHT_YELLOW, CLR_INDIGO, CLR_LIGHT_PEACH, CLR_ORANGE, CLR_MAUVE }; return c[u % 8]; }
static int access_col(const NbCell *c) {
    if (!c->room) return -1;
    const NbRoom *r = &pf.room[c->room];
    return r->pub ? CLR_GREEN : r->unit == 0 ? CLR_MEDIUM_GREY : unit_col(r->unit);
}
static int door_col(const NbCell *c) {
    if (c->flags & NB_PUBLIC_HOURS) return CLR_YELLOW;
    if (c->flags & NB_ASSOC) return CLR_PINK;          // inmates pass it in association hours
    if (c->flags & NB_STAFFREL) return CLR_DARK_RED;   // a secure door, released by staff in a fire
    return c->lock == 0 ? CLR_ORANGE : c->lock == NB_BLDKEY ? CLR_DARK_PURPLE : CLR_RED;
}
static int verdict_col(int v) { return v == NF_OK ? CLR_MEDIUM_GREEN : v == NF_GAP ? CLR_YELLOW : CLR_RED; }
static int det_col(int id) {
    static const int c[] = { CLR_PEACH, CLR_BLUE, CLR_LIME_GREEN, CLR_ORANGE, CLR_PINK, CLR_LIGHT_YELLOW, CLR_INDIGO, CLR_GREEN };
    if (!id) return CLR_DARK_GREY;
    int t = nb_dets[id].type;
    return t == NT_GENERIC ? c[id % 8] : t == NT_BEDROOM ? CLR_PEACH : t == NT_KITCHEN ? CLR_ORANGE :
           t == NT_DINING ? CLR_LIME_GREEN : t == NT_STORAGE ? CLR_INDIGO : t == NT_BARRACKS ? CLR_PINK : CLR_WHITE;
}
static char thing_glyph(const NbThing *t, int *col) {
    *col = CLR_DARK_BROWN;
    if (t->kind == NB_WS) { *col = CLR_DARK_RED; return t->type == NK_WS_STOVE ? 'K' : t->type == NK_WS_COUNTER ? 'C' : 'W'; }
    switch (t->type) {
    case NK_FURN_PLANK_BED: return 'b'; case NKP_FURN_DOUBLE_BED: return 'B'; case NK_FURN_CHAIR: return 'h';
    case NK_FURN_TABLE: return 'T'; case NK_FURN_TOILET: *col = CLR_TRUE_BLUE; return 'w';
    case NK_FURN_TAP: *col = CLR_TRUE_BLUE; return 't'; case NKP_FURN_WARDROBE: return 'A'; case NKP_FURN_DESK: return 'd';
    case NKP_FURN_SOFA: *col = CLR_DARK_PURPLE; return 'S'; case NKP_FURN_TV: *col = CLR_DARKER_BLUE; return 'v';
    case NKP_FURN_BATH: *col = CLR_TRUE_BLUE; return 'U'; case NKP_FURN_SINK: *col = CLR_TRUE_BLUE; return 's';
    case NKP_FURN_FRIDGE: *col = CLR_DARK_BLUE; return 'F'; case NKP_FURN_BIKE_RACK: *col = CLR_DARK_GREY; return '%';
    case NKP_FURN_MAILBOX: *col = CLR_DARK_GREY; return 'm';
    case NKP_FURN_TILL: *col = CLR_DARK_GREEN; return '$'; case NKP_FURN_SHELF: *col = CLR_DARK_BROWN; return '=';
    case NKP_FURN_CRATE: *col = CLR_DARK_GREEN; return 'x'; case NKP_FURN_OVEN: *col = CLR_DARK_RED; return 'O';
    case NKP_FURN_FRYER: *col = CLR_DARK_RED; return 'f';
    case NKP_FURN_CHECKOUT: *col = CLR_DARK_GREEN; return 'P'; case NKP_FURN_BELT: *col = CLR_DARK_GREY; return '-';
    case NKP_FURN_CHILLER: *col = CLR_TRUE_BLUE; return 'c'; case NKP_FURN_CART_BAY: *col = CLR_DARK_GREY; return '&';
    case NKP_FURN_BOTTLE_MACHINE: *col = CLR_DARK_GREEN; return 'R';
    case NKP_FURN_BEER_TAP: *col = CLR_DARK_ORANGE; return 'Y';
    case NKP_FURN_LOCKER: *col = CLR_DARK_GREY; return 'L';
    case NKP_FURN_SEWING_MACHINE: *col = CLR_DARK_BLUE; return 'M'; case NKP_FURN_CUTTING_TABLE: *col = CLR_DARK_BROWN; return '+';
    case NKP_FURN_IRON: *col = CLR_DARK_RED; return 'i'; case NKP_FURN_CLOTHES_RACK: *col = CLR_DARK_PURPLE; return '|';
    case NKP_FURN_MATTRESS: *col = CLR_DARK_GREY; return 'z';
    case NKP_FURN_TENT: *col = CLR_DARK_ORANGE; return '^'; case NKP_FURN_CAR: *col = CLR_DARK_RED; return 'o';
    case NKP_FURN_CAMP_STOVE: *col = CLR_DARK_RED; return '*'; case NKP_FURN_SHOWER: *col = CLR_TRUE_BLUE; return '~';
    case NKP_FURN_POWER_POST: *col = CLR_DARK_ORANGE; return 'p';
    case NKP_FURN_INTAKE_DESK: *col = CLR_DARK_RED; return 'I'; case NKP_FURN_TEA_URN: *col = CLR_DARK_ORANGE; return 'u';
    case NKP_FURN_WELL: *col = CLR_DARK_BLUE; return 'O'; case NKP_FURN_ALTAR: *col = CLR_ORANGE; return '+'; case NKP_FURN_TROUGH: *col = CLR_BROWN; return 'u';
    case NKP_FURN_PORTER_DESK: *col = CLR_DARK_RED; return 'P'; case NKP_FURN_COUCH: *col = CLR_LIGHT_PEACH; return 'h'; case NKP_FURN_HOSPITAL_BED: *col = CLR_WHITE; return 'B'; case NKP_FURN_OP_TABLE: *col = CLR_TRUE_BLUE; return '+'; case NKP_FURN_SPIRITS: *col = CLR_DARK_ORANGE; return '$';
    case NKP_FURN_TICKET_MACHINE: *col = CLR_DARK_BLUE; return 'k'; case NKP_FURN_BENCH: *col = CLR_DARK_BROWN; return '_';
    case NKP_FURN_BIN: *col = CLR_DARK_GREY; return '0'; case NKP_FURN_DEPARTURES: *col = CLR_DARK_BLUE; return 'D';
    }
    return '?';
}

static void draw_map(void) {
    int fit = SCREEN_W / pf.w; int fh = (MAPH - TB) / (pf.h ? pf.h : 1); if (fh < fit) fit = fh; if (fit < 1) fit = 1;   // (a 96 m district fits only at 1 px a metre)
    cs = fit + zoom; if (cs < 1) cs = 1;
    ox = (SCREEN_W - pf.w * cs) / 2 + (int)panX; oy = TB + (MAPH - TB - pf.h * cs) / 2 + (int)panY;
    clip(0, TB, SCREEN_W, MAPH - TB);
    rectfill(0, TB, SCREEN_W, MAPH - TB, level == 0 ? CLR_DARK_GREEN : CLR_DARKER_BLUE);
    int z = level;
    for (int y = 0; y < pf.h; y++) for (int x = 0; x < pf.w; x++) {
        const NbCell *c = &pf.c[z][y][x];
        int px = ox + x * cs, py = oy + y * cs, col = -1;
        int walk = pf_walkable(&pf, x, y, z);
        switch (c->cell) {
        case NK_CELL_WALL:   col = c->wallMat == NK_MAT_BRICK ? CLR_DARK_BROWN : c->wallMat == NKP_MAT_CONCRETE ? CLR_DARK_GREY : c->wallMat == NK_MAT_PINE ? CLR_BROWN : CLR_DARKER_GREY; break;
        case NK_CELL_WINDOW: col = CLR_BLUE; break;
        case NK_CELL_DOOR:   col = overlay == 4 ? door_col(c) : CLR_ORANGE; break;
        case NKP_CELL_RAILING: col = CLR_LIGHT_GREY; break;
        case NKP_CELL_TURNSTILE: col = CLR_GREEN; break;
        case NK_CELL_ELEVATOR: col = CLR_TRUE_BLUE; break;
        default: break;
        }
        if (col >= 0) {
            rectfill(px, py, cs, cs, col);
            if (c->cell == NKP_CELL_RAILING && cs >= 4) rectfill(px + 1, py + 1, cs - 2, cs - 2, CLR_DARKER_BLUE);
            if (c->cell == NK_CELL_WINDOW && cs >= 4) rectfill(px + 1, py + cs / 2, cs - 2, 1, CLR_WHITE);
            if (c->cell == NKP_CELL_TURNSTILE && cs >= 4) for (int i = 0; i < cs / 2; i++) line(px + cs / 2 - i, py + 1 + i, px + cs / 2 + i, py + 1 + i, CLR_DARK_GREEN);
            continue;
        }
        if (!walk) {   // open air: show the level below faintly, so a stair well and a drop read as holes
            if (z > 0) {
                int below = pf.c[z - 1][y][x].cell;
                if (nk_blocks(below) || below == NK_CELL_DOOR) rectfill(px, py, cs, cs, CLR_DARKER_GREY);
            }
            continue;
        }
        int base = c->room ? room_tint(pf.room[c->room].kind) : (z == 0 ? (y >= pf.entY ? CLR_DARK_GREY : CLR_DARK_GREEN) : CLR_LIGHT_GREY);
        if (!c->room && (c->flags & NB_FLOOR) && c->floorMat == NK_MAT_GRAVEL) base = CLR_MEDIUM_GREY;   // gravel roads and lanes
        if (!c->room && z == 0 && (c->flags & NB_FLOOR) && c->floorMat == NKP_MAT_CONCRETE) base = CLR_DARK_GREY;   // a pavement (a corner's side street)
        if (c->cell == NK_CELL_BUSH) base = CLR_DARK_GREEN;
        int moat = c->water >= 4 && !(c->flags & NB_FLOOR);
        if (moat && overlay != 3) base = CLR_DARK_BLUE;
        if (c->flags & NB_DRAWBRIDGE) base = CLR_BROWN;
        if (overlay == 1 && c->room) base = verdict_col(nb_judged[c->room].verdict);
        if (overlay == 2) base = det_col(nb_det[z][y][x]);
        if (overlay == 3) base = nb_reachable[z][y][x] ? CLR_MEDIUM_GREEN : CLR_RED;
        if (overlay == 4) { int a = access_col(c); base = a >= 0 ? a : (z == 0 ? CLR_DARK_GREY : CLR_LIGHT_GREY); }
        uint8_t dk = nb_darkmap[z][y][x];
        if (overlay == 5) base = (dk & DK_HIDE) ? CLR_DARK_RED : (dk & DK_NIGHT) ? ((dk & DK_WATCHED) ? CLR_INDIGO : CLR_DARK_GREY) : CLR_BROWNISH_BLACK;
        rectfill(px, py, cs, cs, base);
        if (overlay == 5 && (dk & DK_SLEEP)) { if (cs >= 4) rectfill(px + cs / 4, py + cs / 3, cs / 2, cs / 3, CLR_ORANGE); else pset(px, py, CLR_ORANGE); }
        if (overlay == 5 && (dk & DK_ROUTE)) { if (cs >= 3) rectfill(px + cs / 2 - (cs >= 6), py + cs / 2 - (cs >= 6), 1 + (cs >= 6), 1 + (cs >= 6), CLR_GREEN); else pset(px, py, CLR_GREEN); }
        if (moat && cs >= 4 && overlay != 3) { pset(px + 1, py + cs / 2, CLR_BLUE); pset(px + cs / 2 + 1, py + cs / 2 - 1, CLR_BLUE); continue; }
        if ((c->flags & NB_DRAWBRIDGE) && cs >= 4) { line(px, py + 1, px + cs - 1, py + 1, CLR_DARK_BROWN); line(px, py + cs - 2, px + cs - 1, py + cs - 2, CLR_DARK_BROWN); continue; }
        if (c->cell == NK_CELL_BUSH) { pset(px + cs / 3, py + cs / 3, CLR_GREEN); pset(px + 2 * cs / 3, py + 2 * cs / 3, CLR_GREEN); continue; }
        if (cs >= 5 && !(overlay == 0 && !c->room)) pset(px, py, CLR_MEDIUM_GREY);
        if (c->cell == NK_CELL_TRACK) {   // sleepers and two rails
            rectfill(px, py, cs, cs, CLR_DARK_BROWN);
            if (cs >= 4) { line(px, py + cs / 4, px + cs - 1, py + cs / 4, CLR_LIGHT_GREY); line(px, py + cs - 1 - cs / 4, px + cs - 1, py + cs - 1 - cs / 4, CLR_LIGHT_GREY); }
            continue;
        }
        if (c->cell == NK_CELL_PLATFORM && cs >= 4) {   // the yellow line along an edge that meets a track
            static const int ddx[] = { 0, 1, 0, -1 }, ddy[] = { -1, 0, 1, 0 };
            for (int d = 0; d < 4; d++) { int nx = x + ddx[d], ny = y + ddy[d];
                if (pf_in(&pf, nx, ny, z) && pf.c[z][ny][nx].cell == NK_CELL_TRACK) {
                    if (ddy[d]) line(px, ddy[d] < 0 ? py + 1 : py + cs - 2, px + cs - 1, ddy[d] < 0 ? py + 1 : py + cs - 2, CLR_YELLOW);
                    else line(ddx[d] < 0 ? px + 1 : px + cs - 2, py, ddx[d] < 0 ? px + 1 : px + cs - 2, py + cs - 1, CLR_YELLOW); } }
        }
        if (nk_is_ramp(c->cell)) {
            rectfill(px, py, cs, cs, (c->flags & NB_ESCALATOR) ? CLR_LIGHT_GREY : CLR_YELLOW);   // an escalator: steel
            int up = c->cell == NK_CELL_RAMP_N;
            for (int i = 0; i < cs / 2; i++) line(px + cs / 2 - i, py + (up ? i + 1 : cs - 2 - i), px + cs / 2 + i, py + (up ? i + 1 : cs - 2 - i), CLR_DARK_BROWN);
        }
        if (nk_is_ladder(c->cell)) { rectfill(px, py, cs, cs, CLR_PEACH); for (int i = 1; i < cs; i += 2) line(px, py + i, px + cs - 1, py + i, CLR_DARK_BROWN); }
    }
    // things
    font(FONT_TINY);
    for (int i = 0; i < pf.nthing; i++) {
        const NbThing *t = &pf.thing[i]; if (t->z != z) continue;
        int col; char g = thing_glyph(t, &col);
        int px = ox + t->x * cs, py = oy + t->y * cs;
        if (cs >= 6) { char s[2] = { g, 0 }; rectfill(px + 1, py + 1, cs - 2, cs - 2, CLR_WHITE); print(s, px + (cs - 3) / 2, py + (cs - 5) / 2, col); }
        else rectfill(px + 1, py + 1, cs - 2 > 0 ? cs - 2 : 1, cs - 2 > 0 ? cs - 2 : 1, col);
        if (NK_IS_PROPOSED(t->type) && t->kind == NB_FURN && cs >= 5) pset(px + cs - 2, py + 1, CLR_PINK);
    }
    // multi-cell workshops: machinery dark, the worker's tile orange, output green, fuel red, initial on it
    for (int i = 0; i < pf.nworks; i++) {
        const NbWorks *w = &pf.works[i]; if (w->z != z) continue;
        const NkWsTemplate *T = &NK_WS_TEMPLATE[w->type];
        for (int ty = 0; ty < T->h; ty++) for (int tx = 0; tx < T->w; tx++) {
            char c = nk_ws_tile(w->type, tx, ty); int px = ox + (w->x + tx) * cs, py = oy + (w->y + ty) * cs;
            rectfill(px, py, cs, cs, c == '#' ? CLR_DARK_BLUE : c == 'X' ? CLR_ORANGE : c == 'O' ? CLR_GREEN : c == 'F' ? CLR_RED : CLR_LIGHT_GREY);
        }
        rect(ox + w->x * cs, oy + w->y * cs, T->w * cs, T->h * cs, CLR_WHITE);
        if (cs >= 5) { const char *n = nk_ws_name(w->type); char s2[2] = { (char)(n[0] - 32), 0 }; font(FONT_TINY); print(s2, ox + w->x * cs + 1, oy + w->y * cs + 1, CLR_WHITE); }
    }
    // belts: a dark strip with a yellow arrow along its direction
    for (int i = 0; i < pf.nbelt; i++) {
        const NbBelt *b = &pf.belt[i]; if (b->z != z) continue;
        int px = ox + b->x * cs, py = oy + b->y * cs, c2 = cs / 2;
        if (pf_works_at(&pf, b->x, b->y, z, 0) < 0) rectfill(px, py, cs, cs, CLR_DARKER_GREY);
        int dx = (b->dir == NK_BELT_E) - (b->dir == NK_BELT_W), dy = (b->dir == NK_BELT_S) - (b->dir == NK_BELT_N);
        line(px + c2 - dx * c2 / 2, py + c2 - dy * c2 / 2, px + c2 + dx * (c2 - 1), py + c2 + dy * (c2 - 1), CLR_YELLOW);
        if (cs >= 5) { pset(px + c2 + dx * (c2 - 1) - dy - dx, py + c2 + dy * (c2 - 1) - dx - dy, CLR_YELLOW); pset(px + c2 + dx * (c2 - 1) + dy - dx, py + c2 + dy * (c2 - 1) + dx - dy, CLR_YELLOW); }
    }
    // stockpiles (with the item a filtered one takes)
    font(FONT_TINY);
    for (int i = 0; i < pf.npile; i++) {
        const NbPile *s = &pf.pile[i]; if (s->z != z) continue;
        rect(ox + s->x * cs, oy + s->y * cs, s->w * cs, s->h * cs, CLR_GREEN);
        if (s->nitem && cs >= 5) { const char *n = nk_item_name(s->item[0]); char s2[2] = { (char)(n[0] - 32), 0 }; print(s2, ox + s->x * cs + 2, oy + s->y * cs + 2, CLR_DARK_GREEN); }
    }
    clip(0, 0, 0, 0);
}

// ---------- the top bar: one cute pixel icon per building kind, then what you're looking at ----------
static void draw_topbar(void) {
    rectfill(0, 0, SCREEN_W, TB, CLR_BROWNISH_BLACK);
    line(0, TB - 1, SCREEN_W, TB - 1, CLR_DARKER_GREY);
    static const UiSprStyle st = { CLR_DARKER_GREY, CLR_DARK_BLUE, CLR_DARK_GREY, CLR_LIGHT_GREY, CLR_YELLOW, CLR_ORANGE };
    int hover = -1;
    for (int i = 0; i < NKINDS; i++) {
        int k = BAR_ORDER[i], bx = 3 + (i % BAR_ROW) * 19, by = 1 + (i / BAR_ROW) * 20;
        if (ui_spr_button_styled(k, bx, by, 18, 19, bkind == k, st)) wantKind = k;
        if (mouse_x() >= bx && mouse_x() < bx + 18 && mouse_y() >= by && mouse_y() < by + 19) hover = k;   // two rows of icons, 19 apart
    }
    font(FONT_SMALL);
    int x = 3 + BAR_ROW * 19 + 5;
    if (hover >= 0 && hover != bkind) print(KIND_NAME[hover], x, 4, CLR_LIGHT_YELLOW);
    else print(KIND_NAME[bkind], x, 4, CLR_ORANGE);
    int z = level;
    print(z == pf.d - 1 ? str("z%d/%d roof", z, pf.d - 1) : str("z%d/%d", z, pf.d - 1), x, 13, CLR_LIGHT_GREY);
    print(vacancy ? str("TAB %s  V %s", OVL[overlay], vc_name(vacancy)) : str("TAB %s  V vacancy", OVL[overlay]), x, 22, vacancy ? CLR_ORANGE : CLR_WHITE);
    print(legend ? "Q/E level  L panel" : "Q/E level  L legend", x, 31, CLR_LIGHT_GREY);
}

// hover: two lines along the bottom of the map. Line 1 = the cell and its room; line 2 = the
// thing on it (and what it provides) or, if none, the flat's household and what it can do.
static void hover_line(int y) {
    (void)y;
    int mx = mouse_x(), my = mouse_y();
    if (my >= MAPH || my < TB || cs <= 0) return;
    int x = (mx - ox) / cs, yy = (my - oy) / cs, z = level;
    if (mx < ox || my < oy || !pf_in(&pf, x, yy, z)) return;
    const NbCell *c = &pf.c[z][yy][x];
    char a[200], b[200]; int n = 0, m = 0; b[0] = 0;
    n += snprintf(a + n, sizeof a - n, "(%d,%d,%d) %s", x, yy, z, nk_cell_name(c->cell));
    if (c->cell != NK_CELL_AIR) n += snprintf(a + n, sizeof a - n, " %s", nk_mat_name(c->wallMat));
    if (c->cell == NK_CELL_DOOR) n += snprintf(a + n, sizeof a - n, ", %s", (c->flags & NB_PUBLIC_HOURS) ? "public in opening hours" :
        c->lock == 0 ? "never locked" : c->lock == NB_BLDKEY ? "building key" : str("key of %s %d", bkind ? "lot" : "flat", c->lock));
    if (c->flags & NB_FLOOR) n += snprintf(a + n, sizeof a - n, ", floor %s", nk_mat_name(c->floorMat));
    if (c->room) {
        NbRoom *r = &pf.room[c->room]; NbJudge *j = &nb_judged[c->room];
        n += snprintf(a + n, sizeof a - n, "  |  %s", rk_name(r->kind));
        if (r->unit) n += pf.unitPeople[r->unit] ? snprintf(a + n, sizeof a - n, " of %s %d", bkind == 0 || bkind == 3 ? "flat" : "lot", r->unit)
                                                 : snprintf(a + n, sizeof a - n, " of the %s", shop_name(pf.unitShop[r->unit] - 1));
        if (r->pub) n += snprintf(a + n, sizeof a - n, " (public)");
        n += snprintf(a + n, sizeof a - n, ", navkit says %s", j->det ? nt_name(j->ntype) : "not a room");
    }
    int ti = pf_thing_at(&pf, x, yy, z);
    char wt = 0; int wi = pf_works_at(&pf, x, yy, z, &wt), bi = pf_belt_at(&pf, x, yy, z), pi = pf_pile_at(&pf, x, yy, z);
    if (wi >= 0) {
        const NbWorks *w = &pf.works[wi]; const NkRecipe *R = nk_recipe(w->type, w->recipe);
        m += snprintf(b + m, sizeof b - m, "workshop %s, bill \"%s\": %s x%d -> %s x%d%s  | this tile: %s%s", nk_ws_name(w->type),
                      R ? R->name : "?", R ? nk_item_name(R->in) : "?", R ? R->inN : 0, R ? nk_item_name(R->out) : "?", R ? R->outN : 0, R && R->fuel ? " (burns fuel)" : "",
                      wt == '#' ? "machinery" : wt == 'X' ? "work (the crafter stands here)" : wt == 'O' ? "output" : wt == 'F' ? "fuel in" : "floor",
                      nb_works_fed[wi] ? "" : "  NEVER FED");
    } else if (bi >= 0) {
        static const char *D[] = { "north", "east", "south", "west", "up", "down" };
        m += snprintf(b + m, sizeof b - m, "conveyor belt, running %s", D[pf.belt[bi].dir]);
    } else if (pi >= 0 && ti < 0) {
        const NbPile *s = &pf.pile[pi]; int isHop = 0;
        for (int k = 0; k < pf.nworks; k++) if (pf.works[k].hopper == pi) { isHop = 1; m += snprintf(b + m, sizeof b - m, "hopper of the %s, ", nk_ws_name(pf.works[k].type)); }
        if (!isHop) m += snprintf(b + m, sizeof b - m, "stockpile, ");
        if (!s->nitem) m += snprintf(b + m, sizeof b - m, "takes anything");
        else { m += snprintf(b + m, sizeof b - m, "takes"); for (int k = 0; k < s->nitem; k++) m += snprintf(b + m, sizeof b - m, " %s", nk_item_name(s->item[k])); }
        int has = 0; for (int it = 0; it < NK_ITEM_TYPE_COUNT; it++) if (nb_pile_has[pi][it]) { m += snprintf(b + m, sizeof b - m, "%s%s", has++ ? ", " : "  | gets: ", nk_item_name(it)); }
    } else if (ti >= 0) {
        const NbThing *t = &pf.thing[ti];
        m += snprintf(b + m, sizeof b - m, "%s %s", t->kind == NB_WS ? "workshop" : "furniture", t->kind == NB_WS ? nk_ws_name(t->type) : nk_furn_name(t->type));
        NbCap cp[4]; int nc = nb_caps(t->kind, t->type, cp);
        for (int k = 0; k < nc && m < 180; k++)
            m += snprintf(b + m, sizeof b - m, "%s%s %d%s", k ? ", " : "  gives ", nb_cap_name(cp[k].cap), cp[k].level,
                          cp[k].places > 1 ? str(" for %d", cp[k].places) : "");
        if (!nc) m += snprintf(b + m, sizeof b - m, "  gives nothing a recipe asks for");
        int fl = nb_capflags(t->kind, t->type);
        if (fl) m += snprintf(b + m, sizeof b - m, "  (navkit today: %s)", fl == NK_CAPF_PREP_SURFACE ? "PREP_SURFACE" : "WATER_SOURCE");
    } else if (c->room) {
        int uid = pf.room[c->room].unit;
        if (uid > 0) {
            NbHome *hm = &nb_home[uid];
            if (pf.unitCamp[uid]) {
                static const char *PK[] = { "tents", "a touring caravan", "a mobile home" };
                for (int i = 0; i < camp_npitch; i++) if (camp_pitch[i].unit == uid)
                    m += snprintf(b + m, sizeof b - m, "pitch %d: campers (%d) with %s", uid, hm->people, PK[camp_pitch[i].kind]);
            }
            else if (bkind == 0 || bkind == 3) { for (int i = 0; i < gal_nunits; i++) if (gal_units[i].id == uid)
                m += snprintf(b + m, sizeof b - m, "flat %d: %d-bed, %s (%d)  can:", uid, gal_units[i].beds, hh_name(gal_units[i].household), hm->people); }
            else if (!hm->people) {   // a business (supermarket, factory): what it can do, not a home
                m += snprintf(b + m, sizeof b - m, "%s (a business, staff only behind):", shop_name(pf.unitShop[uid] - 1));
                for (int k = 0; k < SC_COUNT && m < 190; k++) if (nb_shop_need[uid][k]) m += snprintf(b + m, sizeof b - m, " %s%s", nb_shop_can[uid][k] ? "" : "NO ", sc_name(k));
                for (int k = 0; k < FC_COUNT && m < 190; k++) if (flow.need[k]) m += snprintf(b + m, sizeof b - m, " %s%s", flow.can[k] == flow.need[k] ? "" : "NO ", fc_name(k));
            }
            else { for (int i = 0; i < row_nlots; i++) if (row_lots[i].unit == uid) {
                RowLotInfo *L = &row_lots[i];
                if (L->kind == LOT_SHOP) m += snprintf(b + m, sizeof b - m, "lot %d: %s + flat, %s (%d)  shop:%s%s%s%s  home can:", uid, shop_name(L->shop), hh_name(L->household), hm->people,
                    nb_shop_can[uid][SC_SELL] ? " sell" : " NO sell", nb_shop_can[uid][SC_DISPLAY] ? " display" : " NO display",
                    nb_shop_can[uid][SC_DELIVER] ? " deliveries" : " NO deliveries", nb_shop_can[uid][SC_MAKE] ? "" : " NO make");
                else m += snprintf(b + m, sizeof b - m, "lot %d: row house, %s (%d)  can:", uid, hh_name(L->household), hm->people); } }
            if (hm->people && !pf.unitCamp[uid]) for (int k = 0; k < HC_COUNT && m < 190; k++) if (k != HC_SLEEP && k != HC_TABLE)
                m += snprintf(b + m, sizeof b - m, " %s%s", hm->can[k] ? "" : "NO ", hc_name(k));
            if (hm->people && !pf.unitCamp[uid]) m += snprintf(b + m, sizeof b - m, "  beds %d/%d  at table %d/%d", hm->sleeps, hm->people, hm->tableSeats, hm->people);
        }
    }
    int lines = b[0] ? 2 : 1, top = my > (TB + MAPH) / 2 ? TB : MAPH - 1 - lines * 8;   // stay out of the way of the pointer
    rectfill(0, top, SCREEN_W, lines * 8 + 1, CLR_BLACK);
    print(a, 3, top + 2, CLR_LIGHT_YELLOW);
    if (b[0]) print(b, 3, top + 10, CLR_WHITE);
}

static void draw_panel(void) {
    int y0 = MAPH + 1;
    rectfill(0, MAPH, SCREEN_W, SCREEN_H - MAPH, CLR_BROWNISH_BLACK);
    font(FONT_SMALL);
    // column 1: the lot
    int x = 4, y = y0 + 11;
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
    // column 2: navkit's verdict
    x = 104; y = y0 + 11;
    print("NAVKIT'S VERDICT", x, y, CLR_ORANGE); y += 9;
    int tx = print(str("%d rooms:", score.rooms), x, y, CLR_WHITE) + 4;
    tx = print(str("%d ok ", score.ok), tx, y, CLR_MEDIUM_GREEN);
    tx = print(str("%d gap ", score.gap), tx, y, CLR_YELLOW);
    print(str("%d bug", score.bug), tx, y, score.bug ? CLR_RED : CLR_DARK_GREY); y += 7;
    print(str("flats reachable %d/%d, by stairs %d", score.unitsReach, score.units, score.unitsStairs), x, y, score.unitsStairs == score.units ? CLR_MEDIUM_GREEN : CLR_RED);
    y += 7;
    if (homes.flats) {   // HOMES: what each flat's household can do there (the station model)
        int hx = x; hx = print(str("%d homes can:", homes.flats), hx, y, CLR_WHITE) + 4;
        for (int c = 0; c < HC_COUNT; c++) {
            const char *t = homes.can[c] == homes.flats ? hc_name(c) : str("%s %d", hc_name(c), homes.can[c]);
            hx = print(t, hx, y, homes.can[c] == homes.flats ? CLR_MEDIUM_GREEN : CLR_RED) + 5;
        }
        y += 7;
    }
    {   int bad = access.strangerRooms + access.groupLeaks + access.neighbourRooms;
        print(bad ? str("trespass: stranger %d, other entrance %d, neighbour %d", access.strangerRooms, access.groupLeaks, access.neighbourRooms)
                  : str("nobody gets in where they shouldn't, homes %d/%d", access.unitsHome, access.units), x, y,
              bad || access.unitsHome < access.units ? CLR_RED : CLR_MEDIUM_GREEN); y += 7; }
    if (vacancy) {   // V: the building aged
        int hx = x; hx = print(str("%s:", vc_name(vacancy)), hx, y, CLR_ORANGE) + 4;
        if (vacancy == VC_VACANT) print(str("nobody home, %d windows boarded", vc_boarded), hx, y, CLR_LIGHT_GREY);
        else if (vacancy == VC_ANTIKRAAK) print("a guardian in one room, the doors locked", hx, y, CLR_LIGHT_GREY);
        else if (vacancy == VC_BROKEN) print(vc_fx >= 0 ? str("forced the door at %d,%d (nobody sees it)", vc_fx, vc_fy) : "no door to force", hx, y, CLR_LIGHT_GREY);
        else if (sqS.squats) { hx = print("bed table chair, own lock:", hx, y, CLR_LIGHT_GREY) + 4;
            for (int c = 0; c < SQ_COUNT; c++) hx = print(sq_name(c), hx, y, sqS.can[c] ? CLR_MEDIUM_GREEN : CLR_ORANGE) + 5; }
        else print("nowhere to squat", hx, y, CLR_LIGHT_GREY);
        y += 7; }
    {   // the second reading: at night
        print(darkS.eye ? str("at night: %d%% watched (%d%% by the eye), %d hiding, %d sleep", darkS.night ? darkS.watched * 100 / darkS.night : 0, darkS.night ? darkS.eye * 100 / darkS.night : 0, darkS.hides, darkS.sleeps)
                         : str("at night: %d%% watched, %d hiding, %d sleep (%d unseen)", darkS.night ? darkS.watched * 100 / darkS.night : 0, darkS.hides, darkS.sleeps, darkS.sleepsHidden), x, y, CLR_LIGHT_GREY); y += 7;
        if (darkS.homes) { int hx = x; hx = print("safe housing:", hx, y, CLR_WHITE) + 4;
            for (int c = 0; c < DS_COUNT; c++) hx = print(ds_name(c), hx, y, darkS.can[c] ? CLR_MEDIUM_GREEN : CLR_ORANGE) + 5;
            y += 7; } }
    int anyNeed = 0; for (int c = 0; c < SC_COUNT; c++) anyNeed |= access.need[c] > 0;
    if (access.shops && anyNeed) {   // (a castle or a prison is a 'shop' with nothing to sell: say nothing)
        int hx = x; hx = print(str("%d shops can:", access.shops), hx, y, CLR_WHITE) + 4;
        for (int c = 0; c < SC_COUNT; c++) {
            if (!access.need[c]) continue;
            if (hx > 330) { y += 7; hx = x + 8; }
            const char *t = access.can[c] == access.need[c] ? sc_name(c) : str("%s %d/%d", sc_name(c), access.can[c], access.need[c]);
            hx = print(t, hx, y, access.can[c] == access.need[c] ? CLR_MEDIUM_GREEN : c == SC_STAFF ? CLR_ORANGE : CLR_RED) + 5;   // staff welfare is a norm
        }
        y += 7;
    }
    if (flow.works) {
        int hx = x; hx = print(str("line (%d belts):", flow.belts), hx, y, CLR_WHITE) + 4;
        for (int c = 0; c < FC_COUNT; c++) {
            if (!flow.need[c]) continue;
            if (hx > 330) { y += 7; hx = x + 8; }
            const char *t = flow.can[c] == flow.need[c] ? fc_name(c) : str("%s %d/%d", fc_name(c), flow.can[c], flow.need[c]);
            hx = print(t, hx, y, flow.can[c] == flow.need[c] ? CLR_MEDIUM_GREEN : CLR_RED) + 5;
        }
        y += 7;
    }
    if (casS.casinos) {
        int hx = x; hx = print("casino norms:", hx, y, CLR_WHITE) + 4;
        for (int c = 0; c < CN_COUNT; c++) { if (hx > 330) { y += 7; hx = x + 8; }
            hx = print(cn_name(c), hx, y, casS.can[c] == casS.need[c] ? CLR_MEDIUM_GREEN : CLR_ORANGE) + 5; }
        y += 7;
    }
    if (pubS.places) {
        int hx = x; hx = print("safe design:", hx, y, CLR_WHITE) + 4;
        for (int c = 0; c < PU_COUNT; c++) { if (!pubS.need[c]) continue;
            if (hx > 330) { y += 7; hx = x + 8; }
            hx = print(pu_name(c), hx, y, pubS.can[c] == pubS.need[c] ? CLR_MEDIUM_GREEN : CLR_ORANGE) + 5; }
        y += 7;
    }
    if (barS.bars) {
        int hx = x; hx = print(barS.club ? "club norms:" : "bar norms:", hx, y, CLR_WHITE) + 4;
        for (int c = 0; c < BR_COUNT; c++) { if (!barS.need[c]) continue;
            if (hx > 330) { y += 7; hx = x + 8; }
            hx = print(br_name(c), hx, y, barS.can[c] == barS.need[c] ? CLR_MEDIUM_GREEN : CLR_ORANGE) + 5; }
        y += 7;
    }
    if (cofS.shops) {
        int hx = x; hx = print("AHOJ-G:", hx, y, CLR_WHITE) + 4;
        for (int c = 0; c < CF_COUNT; c++) {
            if (hx > 330) { y += 7; hx = x + 8; }
            hx = print(cf_name(c), hx, y, cofS.can[c] == cofS.need[c] ? CLR_MEDIUM_GREEN : CLR_ORANGE) + 5; }
        y += 7;
    }
    if (polS.stations) {
        int hx = x; hx = print("police norms:", hx, y, CLR_WHITE) + 4;
        for (int c = 0; c < PO_COUNT; c++) {
            if (hx > 330) { y += 7; hx = x + 8; }
            hx = print(po_name(c), hx, y, polS.can[c] == polS.need[c] ? CLR_MEDIUM_GREEN : CLR_ORANGE) + 5;
        }
        y += 7;
    }
    if (villaS.villas) {
        int hx = x; hx = print("villa norms:", hx, y, CLR_WHITE) + 4;
        for (int c = 0; c < VN_COUNT; c++) hx = print(vn_name(c), hx, y, villaS.can[c] == villaS.need[c] ? CLR_MEDIUM_GREEN : CLR_ORANGE) + 5;
        y += 7;
    }
    if (brownS.rows) {
        int hx = x; hx = print("brownstone norms:", hx, y, CLR_WHITE) + 4;
        for (int c = 0; c < BN_COUNT; c++) hx = print(bn_name(c), hx, y, brownS.can[c] == brownS.need[c] ? CLR_MEDIUM_GREEN : CLR_ORANGE) + 5;
        y += 7;
    }
    if (restS.restaurants) {
        int hx = x; hx = print("restaurant norms:", hx, y, CLR_WHITE) + 4;
        for (int c = 0; c < RN_COUNT; c++) { if (!restS.need[c]) continue; if (hx > 330) { y += 7; hx = x + 8; } hx = print(rn_name(c), hx, y, restS.can[c] == restS.need[c] ? CLR_MEDIUM_GREEN : CLR_ORANGE) + 5; }
        y += 7;
    }
    if (nightS.shops) {
        int hx = x; hx = print("night shop norms:", hx, y, CLR_WHITE) + 4;
        for (int c = 0; c < NN_COUNT; c++) hx = print(nnn_name(c), hx, y, nightS.can[c] == nightS.need[c] ? CLR_MEDIUM_GREEN : CLR_ORANGE) + 5;
        y += 7;
    }
    if (parkS.parks) {
        int hx = x; hx = print("park norms:", hx, y, CLR_WHITE) + 4;
        for (int c = 0; c < PK_COUNT; c++) { if (hx > 330) { y += 7; hx = x + 8; } hx = print(pkn_name(c), hx, y, parkS.can[c] == parkS.need[c] ? CLR_MEDIUM_GREEN : CLR_ORANGE) + 5; }
        y += 7;
    }
    if (hosS.hospitals) {
        int hx = x; hx = print("hospital norms:", hx, y, CLR_WHITE) + 4;
        for (int c = 0; c < HN_COUNT; c++) { if (hx > 330) { y += 7; hx = x + 8; } hx = print(hn_name(c), hx, y, hosS.can[c] == hosS.need[c] ? CLR_MEDIUM_GREEN : CLR_ORANGE) + 5; }
        y += 7;
    }
    if (gpS.practices) {
        int hx = x; hx = print("practice norms:", hx, y, CLR_WHITE) + 4;
        for (int c = 0; c < GP_COUNT; c++) { if (hx > 330) { y += 7; hx = x + 8; } hx = print(gpn_name(c), hx, y, gpS.can[c] == gpS.need[c] ? CLR_MEDIUM_GREEN : CLR_ORANGE) + 5; }
        y += 7;
    }
    if (schS.schools) {
        int hx = x; hx = print("school norms:", hx, y, CLR_WHITE) + 4;
        for (int c = 0; c < SN_COUNT; c++) { if (hx > 330) { y += 7; hx = x + 8; } hx = print(sn_name(c), hx, y, schS.can[c] == schS.need[c] ? CLR_MEDIUM_GREEN : CLR_ORANGE) + 5; }
        y += 7;
    }
    if (offS.buildings) {
        int hx = x; hx = print("office norms:", hx, y, CLR_WHITE) + 4;
        for (int c = 0; c < OF_COUNT; c++) { if (hx > 330) { y += 7; hx = x + 8; } hx = print(of_name(c), hx, y, offS.can[c] == offS.need[c] ? CLR_MEDIUM_GREEN : CLR_ORANGE) + 5; }
        y += 7;
    }
    if (fkS.kitchens) {
        int hx = x; hx = print("kitchen norms:", hx, y, CLR_WHITE) + 4;
        for (int c = 0; c < FKN_COUNT; c++) hx = print(fkn_name(c), hx, y, fkS.can[c] == fkS.need[c] ? CLR_MEDIUM_GREEN : CLR_ORANGE) + 5;
        y += 7;
    }
    if (microS.districts) {
        int hx = x; hx = print("district norms:", hx, y, CLR_WHITE) + 4;
        for (int c = 0; c < MR_COUNT; c++) hx = print(mr_name(c), hx, y, microS.can[c] == microS.need[c] ? CLR_MEDIUM_GREEN : CLR_ORANGE) + 5;
        y += 7;
    }
    if (khrS.blocks) {
        int hx = x; hx = print("panel norms:", hx, y, CLR_WHITE) + 4;
        for (int c = 0; c < KN_COUNT; c++) { if (hx > 330) { y += 7; hx = x + 8; } hx = print(kn_name(c), hx, y, khrS.can[c] == khrS.need[c] ? CLR_MEDIUM_GREEN : CLR_ORANGE) + 5; }
        y += 7;
    }
    if (domS.communes) {
        int hx = x; hx = print("commune norms:", hx, y, CLR_WHITE) + 4;
        for (int c = 0; c < DK_COUNT; c++) hx = print(dk_name(c), hx, y, domS.can[c] == domS.need[c] ? CLR_MEDIUM_GREEN : CLR_ORANGE) + 5;
        y += 7;
    }
    if (kommS.flats) {
        int hx = x; hx = print("kommunalka norms:", hx, y, CLR_WHITE) + 4;
        for (int c = 0; c < KM_COUNT; c++) {
            if (!kommS.need[c]) continue;
            if (hx > 330) { y += 7; hx = x + 8; }
            hx = print(km_name(c), hx, y, kommS.can[c] == kommS.need[c] ? CLR_MEDIUM_GREEN : CLR_ORANGE) + 5;
        }
        y += 7;
    }
    if (uniS.unites) {
        int hx = x; hx = print("slab norms:", hx, y, CLR_WHITE) + 4;
        for (int c = 0; c < UN_COUNT; c++) {
            if (!uniS.need[c]) continue;
            if (hx > 330) { y += 7; hx = x + 8; }
            hx = print(un_name(c), hx, y, uniS.can[c] == uniS.need[c] ? CLR_MEDIUM_GREEN : CLR_ORANGE) + 5;
        }
        y += 7;
    }
    if (castS.castles) {
        int hx = x; hx = print("castle norms:", hx, y, CLR_WHITE) + 4;
        for (int c = 0; c < CS_COUNT; c++) {
            if (!castS.need[c]) continue;
            if (hx > 330) { y += 7; hx = x + 8; }
            hx = print(cs_name(c), hx, y, castS.can[c] == castS.need[c] ? CLR_MEDIUM_GREEN : CLR_ORANGE) + 5;
        }
        y += 7;
    }
    if (mallS.malls) {
        int hx = x; hx = print("mall norms:", hx, y, CLR_WHITE) + 4;
        for (int c = 0; c < ML_COUNT; c++) {
            if (!mallS.need[c]) continue;
            if (hx > 330) { y += 7; hx = x + 8; }
            hx = print(ml_name(c), hx, y, mallS.can[c] == mallS.need[c] ? CLR_MEDIUM_GREEN : CLR_ORANGE) + 5;
        }
        y += 7;
    }
    if (stn.stations) {
        int hx = x; hx = print("station norms:", hx, y, CLR_WHITE) + 4;
        for (int c = 0; c < ST_COUNT; c++) {
            if (!stn.need[c]) continue;
            if (hx > 330) { y += 7; hx = x + 8; }
            hx = print(st_name(c), hx, y, stn.can[c] == stn.need[c] ? CLR_MEDIUM_GREEN : CLR_ORANGE) + 5;
        }
        y += 7;
    }
    if (prisn.prisons) {
        int hx = x; hx = print("prison norms:", hx, y, CLR_WHITE) + 4;
        for (int c = 0; c < PR_COUNT; c++) {
            if (!prisn.need[c]) continue;
            if (hx > 330) { y += 7; hx = x + 8; }
            hx = print(pr_name(c), hx, y, prisn.can[c] == prisn.need[c] ? CLR_MEDIUM_GREEN : CLR_ORANGE) + 5;
        }
        y += 7;
    }
    if (shelt.shelters) {
        int hx = x; hx = print("shelter norms:", hx, y, CLR_WHITE) + 4;
        for (int c = 0; c < SH_COUNT; c++) {
            if (!shelt.need[c]) continue;
            if (hx > 330) { y += 7; hx = x + 8; }
            hx = print(sh_name(c), hx, y, shelt.can[c] == shelt.need[c] ? CLR_MEDIUM_GREEN : CLR_ORANGE) + 5;
        }
        y += 7;
    }
    if (camps.pitches) {
        int hx = x; hx = print(str("camp norms (%d pitches):", camps.pitches), hx, y, CLR_WHITE) + 4;
        for (int c = 0; c < CC_COUNT; c++) {
            if (!camps.need[c]) continue;
            if (hx > 330) { y += 7; hx = x + 8; }
            hx = print(cc_name(c), hx, y, camps.can[c] == camps.need[c] ? CLR_MEDIUM_GREEN : CLR_ORANGE) + 5;
        }
        y += 7;
    }
    if (norms.workers) {
        int hx = x; hx = print(str("work norms (%d workers):", norms.workers), hx, y, CLR_WHITE) + 4;
        for (int c = 0; c < NC_COUNT; c++) {
            if (!norms.need[c]) continue;
            if (hx > 330) { y += 7; hx = x + 8; }
            hx = print(nc_name(c), hx, y, norms.can[c] == norms.need[c] ? CLR_MEDIUM_GREEN : CLR_ORANGE) + 5;
        }
        y += 7;
    }
    print(str("%d seeds like this: %d with a bug", seedsTried, seedsBuggy), x, y, seedsBuggy ? CLR_RED : CLR_MEDIUM_GREEN); y += 7;
    if (gal_misfit) {
        char b[160]; int n = snprintf(b, sizeof b, "no spot:");
        for (int k = 0; k < 2; k++) for (int t = 0; t < 256; t++) if (gal_misfit_by[k][t] && n < 150)
            n += snprintf(b + n, sizeof b - n, " %s x%d", k == NB_WS ? nk_ws_name(t) : nk_furn_name(t), gal_misfit_by[k][t]);
        print(b, x, y, CLR_LIGHT_GREY); y += 7;
    }
    {   // capabilities in use that navkit's code doesn't have yet
        int cx = x; cx = print("caps not in navkit code:", cx, y, CLR_LIGHT_GREY) + 4;
        for (int i = 0; i < nb_nwish; i++) {
            if (!(nb_wish[i].what[0] == 'c' && nb_wish[i].what[1] == 'a')) continue;
            int w = text_width(nb_wish[i].name) + 6;
            if (cx + w > 366) { y += 7; cx = x + 8; }
            cx = print(nb_wish[i].name, cx, y, nb_wish[i].what[3] == 'p' ? CLR_LIGHT_PEACH : CLR_PINK) + 6;
        }
        y += 7;
    }
    if (nb_nuntyped) {   // the names, wrapped at the column's edge
        print(str("no room type x%d:", nb_nuntyped), x, y, CLR_YELLOW); y += 7;
        char w[64]; int hx = x + 8; const char *q = nb_untyped;
        while (*q) {
            int n = 0; while (q[n] && q[n] != ',' && n < 62) n++;
            memcpy(w, q, n); w[n] = q[n] == ',' ? ',' : 0; w[n + 1] = 0;
            if (hx > x + 8 && hx + (n + 1) * 4 > 362) { y += 7; hx = x + 8; }
            hx = print(w, hx, y, CLR_YELLOW) + 4;
            q += n; if (*q == ',') q++; while (*q == ' ') q++;
        }
        y += 7;
    }
    y += 2;
    static const int ORDER[] = { NF_BUG, NF_NORM, NF_GAP };
    for (int o = 0; o < 3; o++) {
        int pass = ORDER[o];
        for (int i = 0; i < nb_nfind && y < SCREEN_H - 14; i++) {
            if (nb_find[i].sev != pass) continue;
            print(str("%s%s x%d", pass == NF_NORM ? "NORM: " : "", nb_find[i].msg, nb_find[i].count), x, y,
                  pass == NF_BUG ? CLR_RED : pass == NF_NORM ? CLR_ORANGE : CLR_YELLOW); y += 7;
        }
    }
    // column 3: wishlist
    x = 372; y = y0 + 11;
    print("NAVKIT WOULD NEED", x, y, CLR_PINK); y += 9;
    print("cell material furniture", x, y, CLR_DARK_GREY); y += 8;
    for (int i = 0; i < nb_nwish && y < SCREEN_H - 14; i++) {
        if (nb_wish[i].what[0] == 'c' && nb_wish[i].what[1] == 'a') continue;
        print(nb_wish[i].name, x, y, nb_wish[i].what[0] == 'f' ? CLR_WHITE : nb_wish[i].what[0] == 'm' ? CLR_LIGHT_PEACH : CLR_LIGHT_GREY);
        const char *n = str("%d", nb_wish[i].count);
        print(n, SCREEN_W - 4 - text_width(n), y, CLR_LIGHT_GREY); y += 7;
    }
    hover_line(y0 + 1);
}

// ---------- the legend: swaps in for the bottom panel (L), follows the TAB view ----------
static int lx, ly;
static void lg_head(const char *t) { print(t, lx, ly, CLR_ORANGE); ly += 9; }
static void lg_col(int x) { lx = x; ly = MAPH + 12; }
static void lg_swatch(int col, int inner, const char *label) {   // inner = -1: none
    rectfill(lx, ly, 7, 6, col);
    if (inner >= 0) rectfill(lx + 1, ly + 1, 5, 4, inner);
    print(label, lx + 11, ly, CLR_WHITE); ly += 7;
}
static void lg_glyph(int kind, int type, const char *label) {
    NbThing t = { kind, type, 0, 0, 0 }; int col; char g = thing_glyph(&t, &col); char s[2] = { g, 0 };
    rectfill(lx, ly - 1, 7, 7, CLR_WHITE);
    font(FONT_TINY); print(s, lx + 2, ly, col); font(FONT_SMALL);
    if (NK_IS_PROPOSED(type) && kind == NB_FURN) pset(lx + 6, ly - 1, CLR_PINK);
    print(label, lx + 11, ly, NK_IS_PROPOSED(type) && kind == NB_FURN ? CLR_PINK : CLR_WHITE); ly += 8;
}
// The legend lists ONLY what is on the level you are looking at: it scans the cells, rooms, furniture,
// workshops, belts and stockpiles of this z-level and draws one entry per thing present, flowing
// through as many columns as it needs. The non-plan views (TAB) explain their own colours.
static int lg_colno;
static void lg_flow(int need) { if (ly + need > SCREEN_H - 2) { lg_colno++; lx = 4 + lg_colno * 119; ly = MAPH + 12; } }
static void lg_sec(const char *t) { lg_flow(16); print(t, lx, ly, CLR_ORANGE); ly += 9; }
static void lg_sw(int col, int inner, const char *label) { lg_flow(7); lg_swatch(col, inner, label); }
static void lg_gl(int kind, int type, const char *label) { lg_flow(8); lg_glyph(kind, type, label); }
static const char *lg_pretty(const char *n) {   // "DOUBLE_BED" -> "double bed"
    static char b[32]; int i = 0;
    for (; n[i] && i < 31; i++) b[i] = n[i] == '_' ? ' ' : (n[i] >= 'A' && n[i] <= 'Z') ? n[i] + 32 : n[i];
    b[i] = 0; return b;
}
static void draw_legend(void) {
    rectfill(0, MAPH, SCREEN_W, SCREEN_H - MAPH, CLR_BROWNISH_BLACK);
    font(FONT_SMALL);
    lg_colno = 0; lx = 4; ly = MAPH + 12;
    int z = level;
    // ---- what is on this level ----
    int wallMat[256] = { 0 }, cellHas[256] = { 0 }, holeOverWall = 0, openAir = 0, gravel = 0, kindHas[RK_COUNT] = { 0 }, stairs = 0, escal = 0, water = 0, drawb = 0;
    for (int y = 0; y < pf.h; y++) for (int x = 0; x < pf.w; x++) {
        const NbCell *c = &pf.c[z][y][x];
        cellHas[c->cell & 255] = 1;
        if (nk_is_ramp(c->cell)) { if (c->flags & NB_ESCALATOR) escal = 1; else stairs = 1; }
        if (c->water >= 4 && !(c->flags & NB_FLOOR)) water = 1;
        if (c->flags & NB_DRAWBRIDGE) drawb = 1;
        if (c->cell == NK_CELL_WALL) wallMat[c->wallMat & 255] = 1;
        if (c->room) kindHas[pf.room[c->room].kind] = 1;
        if (!c->room && (c->flags & NB_FLOOR) && c->floorMat == NK_MAT_GRAVEL) gravel = 1;
        if (!pf_walkable(&pf, x, y, z) && c->cell == NK_CELL_AIR) {
            if (z > 0 && (nk_blocks(pf.c[z - 1][y][x].cell) || pf.c[z - 1][y][x].cell == NK_CELL_DOOR)) holeOverWall = 1; else if (z > 0) openAir = 1;
        }
    }
    static uint8_t thingHas[2][256]; memset(thingHas, 0, sizeof thingHas);
    for (int i = 0; i < pf.nthing; i++) if (pf.thing[i].z == z) thingHas[pf.thing[i].kind][pf.thing[i].type] = 1;
    int worksHere = 0, beltsHere = 0, pilesHere = 0, wsType[NK_WS_TYPE_COUNT] = { 0 };
    for (int i = 0; i < pf.nworks; i++) if (pf.works[i].z == z) { worksHere = 1; wsType[pf.works[i].type] = 1; }
    for (int i = 0; i < pf.nbelt; i++) if (pf.belt[i].z == z) beltsHere = 1;
    for (int i = 0; i < pf.npile; i++) if (pf.pile[i].z == z) pilesHere = 1;
    // ---- cells ----
    lg_sec("CELLS");
    if (wallMat[NK_MAT_BRICK]) lg_sw(CLR_DARK_BROWN, -1, "brick wall");
    if (wallMat[NKP_MAT_CONCRETE]) lg_sw(CLR_DARK_GREY, -1, "concrete wall");
    if (wallMat[NK_MAT_PINE]) lg_sw(CLR_BROWN, -1, "wooden wall/fence");
    if (wallMat[NK_MAT_IRON]) lg_sw(CLR_DARKER_GREY, -1, "metal wall");
    if (wallMat[NK_MAT_GRANITE]) lg_sw(CLR_DARKER_GREY, -1, "stone wall");
    if (cellHas[NK_CELL_WINDOW]) { lg_flow(8); rectfill(lx, ly, 7, 6, CLR_BLUE); rectfill(lx + 1, ly + 3, 5, 1, CLR_WHITE); print("window", lx + 11, ly, CLR_WHITE); ly += 8; }
    if (cellHas[NK_CELL_DOOR]) lg_sw(CLR_ORANGE, -1, "door");
    if (cellHas[NKP_CELL_RAILING]) lg_sw(CLR_LIGHT_GREY, CLR_DARKER_BLUE, "railing");
    if (cellHas[NK_CELL_ELEVATOR]) lg_sw(CLR_TRUE_BLUE, -1, "lift shaft");
    if (cellHas[NKP_CELL_TURNSTILE]) lg_sw(CLR_GREEN, -1, "turnstile (in)");
    if (escal) { lg_flow(8); rectfill(lx, ly, 7, 6, CLR_LIGHT_GREY); line(lx + 3, ly + 1, lx + 3, ly + 1, CLR_DARK_BROWN); line(lx + 2, ly + 2, lx + 4, ly + 2, CLR_DARK_BROWN);
        line(lx + 1, ly + 3, lx + 5, ly + 3, CLR_DARK_BROWN); print("escalator", lx + 11, ly, CLR_PINK); ly += 8; }
    if (stairs) {
        lg_flow(8); rectfill(lx, ly, 7, 6, CLR_YELLOW); line(lx + 3, ly + 1, lx + 3, ly + 1, CLR_DARK_BROWN); line(lx + 2, ly + 2, lx + 4, ly + 2, CLR_DARK_BROWN);
        line(lx + 1, ly + 3, lx + 5, ly + 3, CLR_DARK_BROWN); print("stair, arrow=up", lx + 11, ly, CLR_WHITE); ly += 8; }
    if (cellHas[NK_CELL_LADDER_UP] || cellHas[NK_CELL_LADDER_DOWN] || cellHas[NK_CELL_LADDER_BOTH]) {
        lg_flow(8); rectfill(lx, ly, 7, 6, CLR_PEACH); for (int i = 1; i < 6; i += 2) line(lx, ly + i, lx + 6, ly + i, CLR_DARK_BROWN); print("ladder", lx + 11, ly, CLR_WHITE); ly += 8; }
    if (cellHas[NK_CELL_BUSH]) lg_sw(CLR_DARK_GREEN, CLR_GREEN, "hedge (bush)");
    if (gravel) lg_sw(CLR_MEDIUM_GREY, -1, "gravel road");
    if (water) lg_sw(CLR_DARK_BLUE, CLR_BLUE, "moat (water 7/7)");
    if (drawb) lg_sw(CLR_BROWN, CLR_DARK_BROWN, "drawbridge");
    if (cellHas[NK_CELL_TRACK]) lg_sw(CLR_DARK_BROWN, CLR_LIGHT_GREY, "track (navkit)");
    if (cellHas[NK_CELL_PLATFORM]) lg_sw(CLR_LIGHT_GREY, CLR_YELLOW, "platform edge (navkit)");
    if (holeOverWall) lg_sw(CLR_DARKER_GREY, -1, "wall one below");
    if (openAir) lg_sw(CLR_DARKER_BLUE, -1, "open air / a well");
    if (z == 0) lg_sw(CLR_DARK_GREEN, -1, "ground outside");
    // ---- the view's colours ----
    if (overlay == 0) {
        lg_sec("ROOMS");
        int done[RK_COUNT] = { 0 };
        for (int k = 1; k < RK_COUNT; k++) {
            if (!kindHas[k] || done[k]) continue;
            int col = room_tint(k); char lab[40]; int n = snprintf(lab, sizeof lab, "%s", rk_name(k));
            for (int k2 = k + 1; k2 < RK_COUNT; k2++) if (kindHas[k2] && !done[k2] && room_tint(k2) == col) {
                done[k2] = 1; if (n < 22) n += snprintf(lab + n, sizeof lab - n, "/%s", rk_name(k2)); }
            if (n > 22) { lab[21] = '.'; lab[22] = 0; }
            lg_sw(col, -1, lab);
        }
        if (pilesHere) { lg_flow(8); rect(lx, ly, 7, 6, CLR_GREEN); print("stockpile zone", lx + 11, ly, CLR_WHITE); ly += 8; }
    } else if (overlay == 1) {
        lg_sec("NAVKIT VERDICT");
        lg_sw(CLR_MEDIUM_GREEN, -1, "OK: navkit knows");
        lg_sw(CLR_YELLOW, -1, "GAP: no word for it");
        lg_sw(CLR_RED, -1, "BUG: our fault");
    } else if (overlay == 2) {
        lg_sec("NAVKIT'S ROOMS");
        lg_sw(CLR_PEACH, -1, "BEDROOM 1 bed");
        lg_sw(CLR_PINK, -1, "BARRACKS 2+ beds");
        lg_sw(CLR_ORANGE, -1, "KITCHEN");
        lg_sw(CLR_LIME_GREEN, -1, "DINING tbl+chair");
        lg_sw(CLR_INDIGO, -1, "STORAGE pile");
        lg_sw(CLR_BLUE, CLR_GREEN, "GENERIC: own colour");
        lg_sw(CLR_DARK_GREY, -1, "not a room");
    } else if (overlay == 4) {
        lg_sec("ACCESS: WHO MAY");
        lg_sw(CLR_GREEN, -1, "public");
        lg_sw(CLR_MEDIUM_GREY, -1, "shared");
        lg_sw(CLR_PEACH, CLR_BLUE, "a household (colour)");
        lg_sec("DOORS");
        lg_sw(CLR_ORANGE, -1, "never locked");
        lg_sw(CLR_RED, -1, "household key");
        lg_sw(CLR_DARK_PURPLE, -1, "building key");
        lg_sw(CLR_YELLOW, -1, "open hours");
        if (prisn.prisons) { lg_sw(CLR_PINK, -1, "inmates: association"); lg_sw(CLR_DARK_RED, -1, "staff release (fire)"); }
        if (polS.stations) lg_sw(CLR_DARK_RED, -1, "staff release (fire)");
    } else if (overlay == 5) {
        lg_sec("AT NIGHT (23:00)");
        lg_sw(CLR_INDIGO, -1, "public, watched");
        lg_sw(CLR_DARK_GREY, -1, "public, unwatched");
        lg_sw(CLR_DARK_RED, -1, "hiding spot");
        lg_sw(CLR_DARK_GREY, CLR_ORANGE, "rough sleeper's spot");
        lg_sw(CLR_DARK_GREY, CLR_GREEN, "a way home");
        lg_sw(CLR_BROWNISH_BLACK, -1, "locked away");
    } else {
        lg_sec("REACH");
        lg_sw(CLR_MEDIUM_GREEN, -1, "walkable from street");
        lg_sw(CLR_RED, -1, "can't get here");
    }
    // ---- production ----
    if (worksHere || beltsHere) {
        lg_sec("PRODUCTION");
        for (int t = 0; t < NK_WS_TYPE_COUNT; t++) if (wsType[t]) {
            lg_flow(8); rectfill(lx, ly - 1, 7, 7, CLR_DARK_BLUE); char s2[2] = { (char)(nk_ws_name(t)[0] - 32), 0 };
            font(FONT_TINY); print(s2, lx + 2, ly, CLR_WHITE); font(FONT_SMALL); print(nk_ws_name(t), lx + 11, ly, CLR_WHITE); ly += 8; }
        if (worksHere) { lg_sw(CLR_ORANGE, -1, "work tile"); lg_sw(CLR_GREEN, -1, "output tile"); }
        if (beltsHere) { lg_flow(7); rectfill(lx, ly, 7, 6, CLR_DARKER_GREY); line(lx + 1, ly + 3, lx + 5, ly + 3, CLR_YELLOW); pset(lx + 4, ly + 2, CLR_YELLOW); pset(lx + 4, ly + 4, CLR_YELLOW);
                         print("conveyor belt", lx + 11, ly, CLR_WHITE); ly += 7; }
    }
    // ---- furniture: navkit's own, then the proposed (pink: navkit lacks it) ----
    int anyNav = 0, anyProp = 0;
    for (int k = 0; k < 2; k++) for (int t = 0; t < 256; t++) if (thingHas[k][t]) { if (k == NB_FURN && NK_IS_PROPOSED(t)) anyProp = 1; else anyNav = 1; }
    if (anyNav) {
        lg_sec("NAVKIT");
        for (int t = 0; t < 256; t++) if (thingHas[NB_FURN][t] && !NK_IS_PROPOSED(t)) lg_gl(NB_FURN, t, nk_furn_name(t));
        for (int t = 0; t < 256; t++) if (thingHas[NB_WS][t]) lg_gl(NB_WS, t, nk_ws_name(t));
    }
    if (anyProp) {
        lg_sec("PROPOSED");
        for (int t = NK_PROPOSED; t < NKP_FURN_END; t++) if (thingHas[NB_FURN][t]) lg_gl(NB_FURN, t, lg_pretty(nk_furn_name(t)));
    }
    hover_line(MAPH + 2);
}

void draw(void) {
    cls(CLR_BLACK);
    ui_begin();                 // ui.h: snapshot input before the top-bar buttons
    draw_map();
    if (genome[0]) {   // what the seed chose: a strip across the top of the map
        font(FONT_SMALL);
        char g[300]; snprintf(g, sizeof g, "seed chose: %s", genome);
        char *second = 0;   // too long for one line: break at the last comma that fits
        if (text_width(g) > SCREEN_W - 8) for (char *c = g + strlen(g) - 1; c > g; c--) {
            if (*c != ',') continue;
            char keep = c[1]; c[1] = 0; int fits = text_width(g) <= SCREEN_W - 8; c[1] = keep;
            if (fits) { c[1] = 0; second = c + 2; while (*second == ' ') second++; break; }
        }
        int w = text_width(g), w2 = second ? text_width(second) : 0; if (w2 > w) w = w2;
        rectfill(2, TB + 1, w + 4, second ? 15 : 8, CLR_BLACK);
        print(g, 4, TB + 2, CLR_LIGHT_GREY); if (second) print(second, 12, TB + 9, CLR_LIGHT_GREY);
    }
    draw_topbar();
    if (legend) draw_legend(); else draw_panel();
    font(FONT_NORMAL);
    ui_end();                   // ui.h: resolve clicks against the buttons drawn above
}
