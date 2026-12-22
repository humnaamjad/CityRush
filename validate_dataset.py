import csv
import math
import sys


def read_rows(filename, fields):
    rows = []
    try:
        with open(filename, "r", encoding="utf-8-sig", newline="") as file:
            reader = csv.DictReader(file)
            if not reader.fieldnames or any(field not in reader.fieldnames for field in fields):
                raise ValueError("Missing CSV columns")
            for row in reader:
                if None in row or any(row[field] is None or row[field] == "" for field in fields):
                    raise ValueError("Missing or extra fields at row " + str(reader.line_num))
                rows.append(row)
    except (OSError, UnicodeError, csv.Error, ValueError) as error:
        print(filename, error)
        sys.exit(1)
    if not rows:
        print(filename, "is empty")
        sys.exit(1)
    return rows


def check_ids(rows, field, filename):
    ids = set()
    for row in rows:
        value = row[field]
        if value in ids:
            print(filename, "duplicate", field, value)
            return False
        ids.add(value)
    return True


nodes = read_rows("nodes.csv", ["node_id", "latitude", "longitude"])
roads = read_rows("roads.csv", ["road_id", "from_node", "to_node", "distance_km", "travel_time_min"])
places = read_rows("places.csv", ["place_id", "node_id", "place_type", "latitude", "longitude", "nearest_distance_km"])
customers = read_rows("customers.csv", ["customer_id", "home_node_id", "home_latitude", "home_longitude"])

valid = True
for rows, filename, ids, numbers in [
    (nodes, "nodes.csv", ["node_id"], ["latitude", "longitude"]),
    (roads, "roads.csv", ["road_id", "from_node", "to_node"], []),
    (places, "places.csv", ["place_id", "node_id"], ["latitude", "longitude", "nearest_distance_km"]),
    (customers, "customers.csv", ["customer_id", "home_node_id"], ["home_latitude", "home_longitude"]),
]:
    for row in rows:
        try:
            if any(int(row[field]) <= 0 for field in ids):
                raise ValueError()
            if any(not math.isfinite(float(row[field])) for field in numbers):
                raise ValueError()
        except ValueError:
            print(filename, "invalid numeric value:", row)
            valid = False
for rows, field, filename in [
    (nodes, "node_id", "nodes.csv"),
    (roads, "road_id", "roads.csv"),
    (places, "place_id", "places.csv"),
    (customers, "customer_id", "customers.csv"),
]:
    if not check_ids(rows, field, filename):
        valid = False

node_ids = {row["node_id"] for row in nodes}
reverse_roads = {}
invalid_connections = 0
invalid_weights = 0
for row in roads:
    if row["from_node"] not in node_ids or row["to_node"] not in node_ids:
        invalid_connections += 1
        print("Invalid road endpoint:", row["road_id"])
        continue
    try:
        distance = float(row["distance_km"])
        travel_time = float(row["travel_time_min"])
        if not math.isfinite(distance) or not math.isfinite(travel_time) or distance <= 0 or travel_time <= 0:
            raise ValueError()
    except ValueError:
        invalid_weights += 1
        print("Invalid road weight:", row["road_id"])
        continue
    reverse_roads.setdefault(row["to_node"], []).append(row["from_node"])

invalid_places = 0
invalid_customers = 0
for place in places:
    if place["node_id"] not in node_ids:
        invalid_places += 1
        print("Invalid place node:", place["place_id"])
for customer in customers:
    if customer["home_node_id"] not in node_ids:
        invalid_customers += 1
        print("Invalid customer node:", customer["customer_id"])

unreachable = 0
eligible = {"restaurant", "cafe", "fast_food", "bakery"}
for customer in customers:
    home = customer["home_node_id"]
    if home not in node_ids:
        continue
    reached = {home}
    pending = [home]
    while pending:
        current = pending.pop()
        for previous in reverse_roads.get(current, []):
            if previous not in reached:
                reached.add(previous)
                pending.append(previous)
    for place in places:
        if place["place_type"] in eligible and place["node_id"] in node_ids and place["node_id"] not in reached:
            unreachable += 1
            print("Unreachable place", place["place_id"], place["place_name"] if "place_name" in place else "",
                  "to customer", customer["customer_id"])

print("Graph vertices:", len(nodes))
print("Road connections:", len(roads))
print("Places:", len(places))
print("Customers:", len(customers))
print("Invalid connections:", invalid_connections)
print("Invalid distances/times:", invalid_weights)
print("Invalid place nodes:", invalid_places)
print("Invalid customer nodes:", invalid_customers)
print("Unreachable eligible pickup/customer pairs:", unreachable)
if not valid or invalid_connections or invalid_weights or invalid_places or invalid_customers or unreachable:
    print("Dataset validation found problems.")
    sys.exit(1)
print("All dataset checks passed.")
