import csv
import json

from pathlib import Path

from atomic_validation import (
    SPECIES_COLUMNS,
    GEOMETRY_COLUMNS,
    validate_catalog
)


def encode_value(value):
    if value is None:
        return ""

    if isinstance(
        value,
        (dict, list, tuple)
    ):
        return json.dumps(
            value,
            ensure_ascii=False,
            separators=(",", ":"),
            allow_nan=False
        )

    if isinstance(value, float):
        return format(
            value,
            ".12g"
        )

    return value


def write_csv(path, rows, columns):
    path = Path(path)

    with path.open(
        "w",
        encoding="utf-8",
        newline=""
    ) as stream:
        writer = csv.DictWriter(
            stream,
            fieldnames=columns,
            extrasaction="raise"
        )

        writer.writeheader()

        for row in rows:
            writer.writerow({
                column: encode_value(row[column])
                for column in columns
            })


def export_catalog(
    directory,
    species,
    resources
):
    directory = Path(directory)

    directory.mkdir(
        parents=True,
        exist_ok=True
    )

    validate_catalog(
        species,
        resources
    )

    species_path = (
        directory / "atomic_species.csv"
    )

    geometry_path = (
        directory / "atomic_geometry.csv"
    )

    temporary_species = species_path.with_suffix(
        ".csv.tmp"
    )

    temporary_geometry = geometry_path.with_suffix(
        ".csv.tmp"
    )

    try:
        write_csv(
            temporary_species,
            species,
            SPECIES_COLUMNS
        )

        write_csv(
            temporary_geometry,
            resources,
            GEOMETRY_COLUMNS
        )

        temporary_species.replace(
            species_path
        )

        temporary_geometry.replace(
            geometry_path
        )

    finally:
        temporary_species.unlink(
            missing_ok=True
        )

        temporary_geometry.unlink(
            missing_ok=True
        )

    return species_path, geometry_path