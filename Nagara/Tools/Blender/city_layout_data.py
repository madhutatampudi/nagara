"""NAGARA - world 1 hill city layout, laid out by hand (plan 2026-12-01-world1-hill-city-plan.md task 4; all names PLACEHOLDER).

FRAME: Unreal's city frame (NagaraTerrain::CityLocalFrame), in METRES and DEGREES: origin = the market gate's centre on the
ground, +X up the axis toward the temple, +Y to the RIGHT looking uphill (Unreal is left-handed), yaw = Unreal yaw (+X toward
+Y). build_poi_city_layout.py mirrors y and yaw into Blender (right-handed) and writes world1_city_layout.json in this same
Unreal frame, in cm, so Task 6 places it with CityLocalFrame directly.

Ground (world 1, terrain seed 1; owner-approved change 2026-12-01, footprint 200 x 110 m): market level 0 for x 0-33, a 40 m
hillside (0 -> 18.75 m), a forecourt 18.75 m at x 73-82 (the temple stair's toe), a 22 m ramp under the temple stair, the
summit 26 m from x 104 to the back wall. Wall line 1.5 m inside the footprint: x 1.5 and 198.5, y -53.5 and 53.5 (~610 m).

PIECES: (mesh, x, y, yaw, scale, tag). mesh "" = a marker (street_<i>: the street centreline Task 6 walks, in order;
climb_spawn: enemy spots at street turns). The temple and its markers (temple, boss_add, door_back) and the temple's shrines and
niches come from the temple's sockets (build_poi_city_layout.py), not from this list.
"""

# the temple: its model origin (temple floor at hall level), facing -X down the street. Terrace front (local x -14) on x 104,
# stair toe (local -36) on x 82, back steps (local 72) on x 190; floor = summit 26 m + 5.05 m (the temple's terrace base).
TEMPLE = (118.0, 0.0, 0.0)          # x, y, yaw
TEMPLE_Z = 30.75                    # m above the market: summit 26 + 5.05 - 0.3, so the stair's first tread is one step
                                    # (0.25 m) above the forecourt; the terrace base sits 0.3 m into the summit ground

# ------------------------------------------------------------------ the street (market gate to the temple doors)
# Market crossing, leg 1 up the hillside, a stair flight at turn 1, leg 2, a stair flight at turn 2, leg 3 onto the forecourt,
# then the temple's own stair, terrace and plinth steps to its doors. Legs climb at 1:3.5 or flatter.
STREET = [
    (0.0, 0.0), (8.0, 1.5), (16.0, 4.0), (26.0, 7.0), (33.0, 8.5),                # market (level), out at its back corner
    (45.0, -6.4),                                                                # leg 1
    (46.6, -9.5), (47.0, -9.5), (51.0, -9.5), (52.0, -7.0),                      # turn 1: stair flight (toe x 47), turn on its head
    (64.0, 8.0),                                                                 # leg 2
    (65.5, 11.0), (66.0, 11.0), (70.0, 11.0), (71.4, 9.8),                       # turn 2: stair flight (toe x 66)
    (73.5, 6.0), (78.0, 2.0), (81.0, 0.0),                                       # leg 3 onto the forecourt
    (90.0, 0.0), (104.5, 0.0), (112.3, 0.0), (118.3, 0.0), (124.0, 0.0),         # temple stair, terrace, plinth, porch
]
LANES = [   # dead-end side lanes (not walked by the checks): market to a hillside court; forecourt to the east houses
    [(26.0, -14.0), (33.4, -18.0), (39.0, -18.0), (42.8, -20.5), (44.9, -28.2)],
    [(76.5, 8.0), (77.0, 20.0), (78.0, 31.0)],
]
CLIMB_SPAWNS = [(32.0, 11.0), (44.5, -8.0), (54.5, -10.5), (63.0, 11.0), (72.5, 12.5), (78.5, 3.5), (31.0, 4.0)]

# ------------------------------------------------------------------ city wall
X0, X1, Y0 = 1.5, 198.5, 53.5
TOWERS = [  # corners and the turns of the ground (x 33, 73, 104) on both long sides; A whole, B broken
    ("SM_City_Wall_Tower_A", X0, -Y0, 0.0), ("SM_City_Wall_Tower_B", X0, Y0, 90.0),
    ("SM_City_Wall_Tower_A", X1, -Y0, 180.0), ("SM_City_Wall_Tower_A", X1, Y0, 270.0),
    ("SM_City_Wall_Tower_B", 33.0, -Y0, 30.0), ("SM_City_Wall_Tower_A", 33.0, Y0, 0.0),
    ("SM_City_Wall_Tower_A", 73.0, -Y0, 90.0), ("SM_City_Wall_Tower_B", 73.0, Y0, 200.0),
    ("SM_City_Wall_Tower_A", 104.0, -Y0, 0.0), ("SM_City_Wall_Tower_A", 104.0, Y0, 180.0),
    ("SM_City_Wall_Tower_B", 150.0, -Y0, 120.0),
]
TOWER_R = 4.6
GATES = [("SM_City_Gate_Main_A", X0, 0.0, 0.0, 11.3),          # (mesh, x, y, yaw, half span) front faces outside (-X)
         ("SM_City_Gate_Back_A", X1, -12.75, 180.0, 5.0)]      # back gate opposite the temple's back steps (UE y)
# runs of wall between towers and gates: (side, from, to, variants in order). side: "front"/"back" run along y at x X0/X1;
# "left"/"right" run along x at y -Y0/+Y0. Flat runs cycle the Straight variants listed (Breach_* = a walkable breach); sloped
# runs use Wall_Slope_A/B where the ground rises 1 m or more over the piece. Stumps stand in long worn-down stretches.
WALL_RUNS = [
    ("front", -Y0 + TOWER_R, -11.3, ["Whole", "Breach_A", "Cracked", "Whole"]),
    ("front", 11.3, Y0 - TOWER_R, ["Leaning", "Stump", "Stump", "Whole"]),
    ("left", X0 + TOWER_R, 33.0 - TOWER_R, ["Cracked", "Breach_B", "Whole"]),
    ("right", X0 + TOWER_R, 33.0 - TOWER_R, ["Whole", "Stump", "Leaning"]),
    ("left", 33.0 + TOWER_R, 73.0 - TOWER_R, ["Slope"]),
    ("right", 33.0 + TOWER_R, 73.0 - TOWER_R, ["Slope"]),
    ("left", 73.0 + TOWER_R, 104.0 - TOWER_R, ["Whole", "Slope", "Cracked"]),
    ("right", 73.0 + TOWER_R, 104.0 - TOWER_R, ["Leaning", "Slope", "Whole"]),
    ("left", 104.0 + TOWER_R, 150.0 - TOWER_R, ["Whole", "Stump", "Stump", "Cracked", "Whole"]),
    ("left", 150.0 + TOWER_R, X1 - TOWER_R, ["Leaning", "Whole", "Stump", "Stump", "Cracked"]),
    ("right", 104.0 + TOWER_R, X1 - TOWER_R, ["Whole", "Cracked", "Stump", "Breach_A", "Stump", "Stump", "Whole", "Leaning",
                                             "Whole"]),
    ("back", -Y0 + TOWER_R, -17.75, ["Whole", "Stump", "Cracked", "Whole"]),
    ("back", -7.75, Y0 - TOWER_R, ["Whole", "Leaning", "Stump", "Breach_B", "Stump", "Whole"]),
]

# ------------------------------------------------------------------ houses (door faces local -X: yaw 0 looks downhill)
# 3-4 sizes; on the hillside they face downhill (their backs cut into the slope), on the level ground they face the street or
# the market. No two neighbours share mesh and yaw.
H = "SM_City_House_"
HOUSES = [
    # market, south row facing the plaza (+Y), north row facing it (-Y), and the back corner
    (H + "L_Whole", 8.0, -33.0, -82.0), (H + "M_HalfFallen", 17.5, -35.0, -97.0), (H + "S_Roofless", 25.5, -31.0, -72.0),
    (H + "XL_Roofless", 9.0, 33.0, 95.0), (H + "M_Whole", 19.5, 34.5, 84.0), (H + "L_HalfFallen", 28.0, 28.0, 101.0),
    (H + "S_Whole", 29.0, -24.5, -8.0),
    # hillside, along leg 1 and the lane court
    (H + "M_Roofless", 43.0, 7.5, 14.0), (H + "S_HalfFallen", 39.0, 17.0, -9.0), (H + "L_Roofless", 37.5, -9.0, 22.0),
    (H + "S_Whole", 45.0, -15.5, -18.0), (H + "M_Whole", 53.0, -28.0, 8.0), (H + "S_Roofless", 36.5, -31.0, -31.0),
    # hillside, along leg 2
    (H + "M_HalfFallen", 52.0, 4.0, -12.0), (H + "S_Whole", 57.5, -14.0, 19.0), (H + "L_Whole", 61.0, 18.0, 5.0),
    (H + "S_HalfFallen", 63.0, -4.0, -26.0), (H + "M_Roofless", 50.0, 22.0, 27.0),
    # hillside under the forecourt
    (H + "S_Roofless", 68.5, -8.5, 11.0), (H + "M_Whole", 64.5, 26.0, -16.0),
    # forecourt: east lane houses and the west row (level ground)
    (H + "XL_HalfFallen", 78.0, 38.0, 180.0), (H + "L_HalfFallen", 78.0, -19.0, -90.0), (H + "M_HalfFallen", 77.5, -29.0, -76.0),
    (H + "S_HalfFallen", 79.5, 23.5, 105.0),
    # summit sides, below the temple terrace's flanks
    (H + "XL_Whole", 110.0, -41.0, -95.0), (H + "L_Roofless", 113.0, 42.0, 82.0),
]

# ------------------------------------------------------------------ market, street pieces, terrace walls
MARKET = [
    ("SM_City_Fountain_A", 14.5, -10.0, 15.0),
    ("SM_City_Stall_A", 6.0, -21.0, -84.0), ("SM_City_Stall_B", 11.0, -23.5, -101.0), ("SM_City_Stall_C", 18.5, -22.0, -70.0),
    ("SM_City_Stall_A", 7.0, 18.0, 92.0), ("SM_City_Stall_C", 13.0, 20.5, 75.0), ("SM_City_Stall_B", 22.5, 21.0, 104.0),
    ("SM_City_Awning_A", 23.5, -20.0, -95.0), ("SM_City_Awning_B", 18.0, 16.5, 70.0),
    ("SM_City_Cart_Broken", 4.5, -11.5, 35.0), ("SM_City_Cart_Whole", 27.0, 16.0, -20.0), ("SM_City_Cart_Broken", 24.0, -11.0, 140.0),
    ("SM_City_Scale_A", 9.5, -16.5, 10.0), ("SM_City_PotSet_A", 15.5, -16.5, -40.0), ("SM_City_PotSet_A", 10.0, 13.5, 160.0),
    ("SM_City_Chains_A", 20.0, -17.0, 0.0),
    ("SM_City_Paving_A", 12.0, 2.0, 0.0), ("SM_City_Paving_B", 17.0, 4.0, 90.0), ("SM_City_Paving_A", 22.0, 6.0, 180.0),
    ("SM_City_Paving_B", 77.0, 2.0, 0.0), ("SM_City_Paving_A", 79.0, -3.0, 270.0),
]
STREET_PIECES = [   # stair flights at the turns (toe centre, climbing +X) and the lane ramp (1:8, across the hillside)
    ("SM_City_StreetStair_A", 47.0, -9.5, 0.0), ("SM_City_StreetStair_A", 66.0, 11.0, 0.0),
    ("SM_City_StreetStair_A", 33.4, -18.0, 0.0), ("SM_City_StreetRamp_A", 42.8, -20.5, -74.5),
]
TERRACE_WALLS = [   # retaining walls at the foot of the hillside behind the market (they retain toward +X)
    ("SM_City_TerraceWall_A", 32.0, -32.0, 0.0), ("SM_City_TerraceWall_B", 32.5, 42.0, 0.0),
    ("SM_City_TerraceWall_A", 72.0, -38.0, 0.0),
]
