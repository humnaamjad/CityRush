
import xml.etree.ElementTree as ET
import csv
import math

# --------------------------------
# 1. Read the OSM file
# --------------------------------

tree = ET.parse("islamabad_f6_f7.osm")
root = tree.getroot()

print("Reading OpenStreetMap data...")


# --------------------------------
# 2. Store all geographic nodes
# --------------------------------

all_nodes = {}

for node in root.findall("node"):
    node_id = node.get("id")
    lat = float(node.get("lat"))
    lon = float(node.get("lon"))

    all_nodes[node_id] = (lat, lon)


# --------------------------------
# 3. Extract road ways
# --------------------------------

ways = []
node_usage = {}

allowed_roads = [
    "motorway", "trunk", "primary", "secondary",
    "tertiary", "unclassified", "residential",
    "living_street", "service"
]

for way in root.findall("way"):

    tags = {}

    for tag in way.findall("tag"):
        tags[tag.get("k")] = tag.get("v")

    road_type = tags.get("highway")

    if road_type not in allowed_roads:
        continue

    node_ids = []

    for nd in way.findall("nd"):
        node_ids.append(nd.get("ref"))

    if len(node_ids) < 2:
        continue

    ways.append({
        "nodes": node_ids,
        "type": road_type,
        "oneway": tags.get("oneway", ""),
        "junction": tags.get("junction", "")
    })

    # Count how many different roads use each node
    for node_id in set(node_ids):
        if node_id not in node_usage:
            node_usage[node_id] = 0

        node_usage[node_id] += 1


# --------------------------------
# 4. Identify important graph nodes
# --------------------------------

important_nodes = set()

for way in ways:

    node_ids = way["nodes"]

    # Every road endpoint is important
    important_nodes.add(node_ids[0])
    important_nodes.add(node_ids[-1])

    # Shared nodes are potential intersections
    for node_id in node_ids:
        if node_usage[node_id] > 1:
            important_nodes.add(node_id)


# --------------------------------
# 5. Calculate distance between points
# --------------------------------

def calculate_distance(lat1, lon1, lat2, lon2):

    radius = 6371

    lat1 = math.radians(lat1)
    lon1 = math.radians(lon1)
    lat2 = math.radians(lat2)
    lon2 = math.radians(lon2)

    dlat = lat2 - lat1
    dlon = lon2 - lon1

    a = (
        math.sin(dlat / 2) ** 2
        + math.cos(lat1) * math.cos(lat2)
        * math.sin(dlon / 2) ** 2
    )

    c = 2 * math.atan2(math.sqrt(a), math.sqrt(1 - a))

    return radius * c


# --------------------------------
# 6. Estimated road speeds (km/h)
# --------------------------------

road_speeds = {
    "motorway": 80,
    "trunk": 60,
    "primary": 50,
    "secondary": 40,
    "tertiary": 35,
    "unclassified": 25,
    "residential": 25,
    "living_street": 10,
    "service": 15
}


# --------------------------------
# 7. Create graph edges
# --------------------------------

roads = []
road_number = 1

for way in ways:

    node_ids = way["nodes"]
    road_type = way["type"]

    speed = road_speeds[road_type]

    # Find important nodes along this road
    important_indexes = []

    for i in range(len(node_ids)):
        if node_ids[i] in important_nodes:
            important_indexes.append(i)

    # Connect consecutive important nodes
    for i in range(len(important_indexes) - 1):

        start = important_indexes[i]
        end = important_indexes[i + 1]

        from_node = node_ids[start]
        to_node = node_ids[end]

        distance = 0

        # Include all points between the two intersections
        for j in range(start, end):

            point1 = all_nodes[node_ids[j]]
            point2 = all_nodes[node_ids[j + 1]]

            distance += calculate_distance(
                point1[0], point1[1],
                point2[0], point2[1]
            )

        travel_time = (distance / speed) * 60

        oneway = way["oneway"]

        # Roundabouts are normally one-way unless tagged otherwise
        is_oneway = (
            oneway in ["yes", "1", "true"]
            or (way["junction"] == "roundabout" and oneway not in ["no", "0", "false"])
            or (road_type == "motorway" and oneway not in ["no", "0", "false"])
        )

        reverse_only = oneway == "-1"

        # Add the permitted direction
        if reverse_only:
            from_node, to_node = to_node, from_node

        roads.append([
            road_number,
            from_node,
            to_node,
            round(distance, 4),
            round(travel_time, 3),
            road_type
        ])

        road_number += 1

        # Add reverse direction for two-way roads
        if not is_oneway and not reverse_only:

            roads.append([
                road_number,
                to_node,
                from_node,
                round(distance, 4),
                round(travel_time, 3),
                road_type
            ])

            road_number += 1


# --------------------------------
# 8. Generate nodes.csv
# --------------------------------

with open("nodes.csv", "w", newline="") as file:

    writer = csv.writer(file)

    writer.writerow(["node_id", "latitude", "longitude"])

    for node_id in sorted(important_nodes, key=int):

        if node_id in all_nodes:

            lat, lon = all_nodes[node_id]

            writer.writerow([node_id, lat, lon])


# --------------------------------
# 9. Generate roads.csv
# --------------------------------

with open("roads.csv", "w", newline="") as file:

    writer = csv.writer(file)

    writer.writerow([
        "road_id",
        "from_node",
        "to_node",
        "distance_km",
        "travel_time_min",
        "road_type"
    ])

    writer.writerows(roads)


# --------------------------------
# 10. Display results
# --------------------------------

print("\nConversion completed!")

print("Total OSM nodes:", len(all_nodes))
print("Total road ways:", len(ways))
print("Graph vertices:", len(important_nodes))
print("Directed road connections:", len(roads))

print("\nGenerated files:")
print("1. nodes.csv")
print("2. roads.csv")
