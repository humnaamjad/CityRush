import json
import csv
import math

# Calculate distance between two geographic coordinates
def calculate_distance(lat1, lon1, lat2, lon2):

    R = 6371

    lat1 = math.radians(lat1)
    lon1 = math.radians(lon1)
    lat2 = math.radians(lat2)
    lon2 = math.radians(lon2)

    dlat = lat2 - lat1
    dlon = lon2 - lon1

    a = math.sin(dlat / 2)**2 + math.cos(lat1) * math.cos(lat2) * math.sin(dlon / 2)**2

    c = 2 * math.atan2(math.sqrt(a), math.sqrt(1 - a))

    return R * c


# Read road graph vertices
nodes = []

with open("nodes.csv", "r") as file:
    reader = csv.DictReader(file)

    for row in reader:
        nodes.append({
            "node_id": row["node_id"],
            "latitude": float(row["latitude"]),
            "longitude": float(row["longitude"])
        })


# Read OSM places
with open("islamabad_places.json", "r", encoding="utf-8") as file:
    data = json.load(file)


places = []

for element in data["elements"]:

    tags = element.get("tags", {})

    if "name" not in tags:
        continue

    # Get coordinates
    if element["type"] == "node":
        lat = element.get("lat")
        lon = element.get("lon")
    else:
        center = element.get("center", {})
        lat = center.get("lat")
        lon = center.get("lon")

    if lat is None or lon is None:
        continue

    # Identify place type
    place_type = tags.get("amenity", tags.get("shop", "other"))

    # Find nearest graph vertex
    nearest_node = None
    min_distance = float("inf")

    for node in nodes:

        distance = calculate_distance(
            lat, lon,
            node["latitude"],
            node["longitude"]
        )

        if distance < min_distance:
            min_distance = distance
            nearest_node = node

    places.append({
        "place_name": tags["name"],
        "latitude": lat,
        "longitude": lon,
        "node_id": nearest_node["node_id"],
        "place_type": place_type,
        "nearest_distance_km": round(min_distance, 4)
    })


# Save places.csv
with open("places.csv", "w", newline="", encoding="utf-8") as file:

    fieldnames = [
        "place_id",
        "place_name",
        "latitude",
        "longitude",
        "node_id",
        "place_type",
        "nearest_distance_km"
    ]

    writer = csv.DictWriter(file, fieldnames=fieldnames)
    writer.writeheader()

    for i, place in enumerate(places, start=1):
        place["place_id"] = i
        writer.writerow(place)


print("Places conversion completed!")
print("Total places:", len(places))