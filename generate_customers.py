import csv
import xml.etree.ElementTree as ET
import random
import math

OSM_FILE = "islamabad_buildings.osm"
NODES_FILE = "nodes.csv"
OUTPUT_FILE = "customers.csv"

CUSTOMER_COUNT = 20
MAX_DISTANCE_KM = 0.2

names = [
    "Ali", "Ahmed", "Sara", "Ayesha", "Usman",
    "Fatima", "Hamza", "Zainab", "Hassan", "Mariam",
    "Bilal", "Hira", "Daniyal", "Noor", "Saad",
    "Amna", "Omar", "Iqra", "Taha", "Laiba"
]

residential_types = [
    "house",
    "apartments",
    "residential",
    "detached",
    "semidetached_house"
]

# Load road-network nodes
road_nodes = []

with open(NODES_FILE, "r") as file:
    reader = csv.DictReader(file)

    for row in reader:
        road_nodes.append({
            "node_id": row["node_id"],
            "latitude": float(row["latitude"]),
            "longitude": float(row["longitude"])
        })

# Load building OSM data
tree = ET.parse(OSM_FILE)
root = tree.getroot()

osm_nodes = {}

for node in root.findall("node"):
    osm_nodes[node.attrib["id"]] = (
        float(node.attrib["lat"]),
        float(node.attrib["lon"])
    )

# Find explicitly residential buildings
buildings = []

for way in root.findall("way"):
    tags = {}

    for tag in way.findall("tag"):
        tags[tag.attrib["k"]] = tag.attrib["v"]

    if tags.get("building") not in residential_types:
        continue

    coordinates = []

    for nd in way.findall("nd"):
        ref = nd.attrib["ref"]

        if ref in osm_nodes:
            coordinates.append(osm_nodes[ref])

    if len(coordinates) < 3:
        continue

    latitude = sum(p[0] for p in coordinates) / len(coordinates)
    longitude = sum(p[1] for p in coordinates) / len(coordinates)

    buildings.append({
        "building_id": way.attrib["id"],
        "latitude": latitude,
        "longitude": longitude
    })

# Find nearest road node for every building
valid_customers = {}

for building in buildings:
    nearest_node = None
    shortest_distance = float("inf")

    for node in road_nodes:
        lat1 = math.radians(building["latitude"])
        lat2 = math.radians(node["latitude"])

        dlat = lat2 - lat1
        dlon = math.radians(
            node["longitude"] - building["longitude"]
        )

        a = (
            math.sin(dlat / 2) ** 2
            + math.cos(lat1) * math.cos(lat2)
            * math.sin(dlon / 2) ** 2
        )

        distance = 6371 * 2 * math.atan2(
            math.sqrt(a), math.sqrt(1 - a)
        )

        if distance < shortest_distance:
            shortest_distance = distance
            nearest_node = node

    if shortest_distance <= MAX_DISTANCE_KM:
        node_id = nearest_node["node_id"]

        if node_id not in valid_customers:
            valid_customers[node_id] = {
                "building_id": building["building_id"],
                "home_node_id": node_id,
                "home_latitude": building["latitude"],
                "home_longitude": building["longitude"],
                "distance": shortest_distance
            }

# Select 20 unique customer locations
locations = list(valid_customers.values())

print("Residential buildings found:", len(buildings))
print("Unique valid home locations:", len(locations))

if len(locations) < CUSTOMER_COUNT:
    print("Not enough unique residential locations.")
    print("Required:", CUSTOMER_COUNT)
    raise SystemExit

random.seed(42)
selected = random.sample(locations, CUSTOMER_COUNT)

# Generate final CSV
with open(OUTPUT_FILE, "w", newline="") as file:
    writer = csv.writer(file)

    writer.writerow([
        "customer_id",
        "customer_name",
        "home_node_id",
        "home_latitude",
        "home_longitude",
        "source_building_id",
        "nearest_distance_km"
    ])

    for i, customer in enumerate(selected):
        writer.writerow([
            1001 + i,
            names[i],
            customer["home_node_id"],
            round(customer["home_latitude"], 7),
            round(customer["home_longitude"], 7),
            customer["building_id"],
            round(customer["distance"], 4)
        ])

print("\nFinal customers.csv created successfully!")
print("Total customers:", CUSTOMER_COUNT)
