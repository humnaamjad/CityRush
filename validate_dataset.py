import csv

# --------------------------------
# 1. Read graph vertices
# --------------------------------

nodes = set()

with open("nodes.csv", "r") as file:
    reader = csv.DictReader(file)

    for row in reader:
        nodes.add(row["node_id"])

print("Total graph vertices:", len(nodes))


# --------------------------------
# 2. Read and validate road connections
# --------------------------------

total_roads = 0
invalid_connections = 0
invalid_weights = 0

with open("roads.csv", "r") as file:
    reader = csv.DictReader(file)

    for row in reader:
        total_roads += 1

        from_node = row["from_node"]
        to_node = row["to_node"]

        distance = float(row["distance_km"])
        travel_time = float(row["travel_time_min"])

        # Check whether both vertices exist
        if from_node not in nodes or to_node not in nodes:
            invalid_connections += 1

        # Check whether weights are positive
        if distance <= 0 or travel_time <= 0:
            invalid_weights += 1


# --------------------------------
# 3. Display validation results
# --------------------------------

print("\nDataset Validation Results")
print("--------------------------")

print("Total road connections:", total_roads)
print("Invalid connections:", invalid_connections)
print("Invalid distances/times:", invalid_weights)

if invalid_connections == 0 and invalid_weights == 0:
    print("\nAll basic validation checks passed!")
else:
    print("\nSome problems were found. Check the dataset.")
