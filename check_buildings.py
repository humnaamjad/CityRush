import xml.etree.ElementTree as ET
from collections import Counter

tree = ET.parse("islamabad_buildings.osm")
root = tree.getroot()

osm_nodes = {}

for node in root.findall("node"):
    osm_nodes[node.attrib["id"]] = (
        node.attrib["lat"],
        node.attrib["lon"]
    )

building_types = Counter()
valid_buildings = 0

for way in root.findall("way"):
    tags = {}

    for tag in way.findall("tag"):
        tags[tag.attrib["k"]] = tag.attrib["v"]

    if "building" in tags:
        building_types[tags["building"]] += 1

        coordinates = [
            nd.attrib["ref"]
            for nd in way.findall("nd")
            if nd.attrib["ref"] in osm_nodes
        ]

        if len(coordinates) >= 3:
            valid_buildings += 1

print("OSM nodes:", len(osm_nodes))
print("Building types:", building_types)
print("Buildings with valid coordinates:", valid_buildings)
