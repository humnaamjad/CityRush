import csv

# Load valid road node IDs
node_ids = set()

with open("nodes.csv", "r") as file:
    reader = csv.DictReader(file)

    for row in reader:
        node_ids.add(row["node_id"])

# Validate customer records
customer_ids = set()
home_nodes = set()
total = 0
invalid_nodes = 0
duplicate_customers = 0
duplicate_homes = 0

with open("customers.csv", "r") as file:
    reader = csv.DictReader(file)

    for row in reader:
        total += 1

        customer_id = row["customer_id"]
        home_node = row["home_node_id"]

        if customer_id in customer_ids:
            duplicate_customers += 1

        if home_node in home_nodes:
            duplicate_homes += 1

        customer_ids.add(customer_id)
        home_nodes.add(home_node)

        if home_node not in node_ids:
            invalid_nodes += 1

print("Total customers:", total)
print("Unique customer IDs:", len(customer_ids))
print("Unique home nodes:", len(home_nodes))
print("Invalid home nodes:", invalid_nodes)
print("Duplicate customer IDs:", duplicate_customers)
print("Duplicate home nodes:", duplicate_homes)

if(
    total == 20
    and invalid_nodes == 0
    and duplicate_customers == 0
    and duplicate_homes == 0
):
    print("\nALL CUSTOMER DATA VALIDATION CHECKS PASSED!")
else:
    print("\nVALIDATION FAILED!")
