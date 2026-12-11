import math

import numpy as np

from atomic_electronic import ORBITAL_NAMES

from atomic_orbitals import (
    radial_wavefunction,
    probability_radius,
    evaluate_wavefunction,
    occupied_orbitals
)

from atomic_fields import (
    ElectronicDensity,
    electronic_signature,
    build_compact_fields
)

from atomic_surfaces import (
    SURFACE_PROBABILITY,
    ORBITAL_TRIANGLES,
    DENSITY_TRIANGLES,
    radial_surfaces,
    spatial_surface
)

from atomic_clouds import (
    CLOUD_PROBABILITY,
    POINTS_PER_ELECTRON,
    MAX_ORBITAL_POINTS,
    sample_orbital,
    orbital_markers,
    nuclear_markers
)


GEOMETRY_PRECISION = 8


def serialize_array(values):
    if values is None:
        return []

    array = np.asarray(values)

    if np.issubdtype(array.dtype, np.integer):
        return array.tolist()

    if not np.all(np.isfinite(array)):
        raise ValueError("Nonfinite geometry data")

    return np.round(
        array,
        GEOMETRY_PRECISION
    ).tolist()


class GeometryCatalog:
    def __init__(self):
        self.resources = []
        self.cache = {}
        self.cloud_cache = {}

        self.sphere_id = self.register(
            ("sphere",),
            name="Unit sphere",
            geometry_type="sphere",
            primitive="analytic_sphere",
            parameters={"radius": 1.0}
        )

    def register(
        self,
        key,
        name,
        geometry_type,
        primitive,
        parameters=None,
        vertices=None,
        normals=None,
        indices=None,
        phase=None
    ):
        if key in self.cache:
            return self.cache[key]

        geometry_id = len(self.resources) + 1

        resource = {
            "geometry_id": geometry_id,
            "name": name,
            "type": geometry_type,
            "primitive": primitive,
            "parameters": parameters or {},
            "vertices": serialize_array(vertices),
            "normals": serialize_array(normals),
            "indices": serialize_array(indices),
            "phase": serialize_array(phase)
        }

        self.resources.append(resource)
        self.cache[key] = geometry_id

        return geometry_id

    def orbital_surface(self, n, l, index):
        key = ("orbital_surface", n, l, index)

        if key in self.cache:
            return self.cache[key]

        name = f"{n}{ORBITAL_NAMES[l][index]}"

        extent = (
            probability_radius(n, l, 0.99999)
            * 1.1
        )

        if l == 0:
            def wavefunction(r):
                return (
                    radial_wavefunction(n, 0, r)
                    / math.sqrt(4 * math.pi)
                )

            def evaluator(r):
                return wavefunction(r) ** 2

            surfaces, metadata = radial_surfaces(
                evaluator,
                extent,
                minimum_scale=1.0,
                expected=1.0,
                wavefunction=wavefunction
            )

            return self.register(
                key,
                name=name,
                geometry_type="orbital_surface",
                primitive="analytic_spheres",
                parameters={
                    "sphere_id": self.sphere_id,
                    "surfaces": surfaces,
                    "coordinate_system": "normalized",
                    "target_containment": SURFACE_PROBABILITY,
                    **metadata
                }
            )

        def wavefunction(x, y, z):
            return evaluate_wavefunction(
                n, l, index, x, y, z
            )

        def evaluator(x, y, z):
            return wavefunction(x, y, z) ** 2

        vertices, normals, faces, metadata = (
            spatial_surface(
                evaluator,
                extent,
                minimum_scale=1.0,
                expected=1.0,
                budget=ORBITAL_TRIANGLES
            )
        )

        phase = np.sign(
            wavefunction(*vertices.T)
        ).astype(np.int8)

        return self.register(
            key,
            name=name,
            geometry_type="orbital_surface",
            primitive="triangles",
            parameters={
                "coordinate_system": "normalized",
                "target_containment": SURFACE_PROBABILITY,
                **metadata
            },
            vertices=vertices,
            normals=normals,
            indices=faces,
            phase=phase
        )

    def cloud_points(self, n, l, index):
        key = (n, l, index)

        if key not in self.cloud_cache:
            self.cloud_cache[key] = sample_orbital(
                n, l, index
            )

        return self.cloud_cache[key]

    def orbital_cloud(self, n, l, index):
        key = ("orbital_cloud", n, l, index)

        if key in self.cache:
            return self.cache[key]

        return self.register(
            key,
            name=f"{n}{ORBITAL_NAMES[l][index]} cloud",
            geometry_type="orbital_cloud",
            primitive="points",
            parameters={
                "coordinate_system": "normalized",
                "containment": CLOUD_PROBABILITY,
                "points_per_electron": POINTS_PER_ELECTRON,
                "maximum_points": MAX_ORBITAL_POINTS
            },
            vertices=self.cloud_points(n, l, index)
        )

    def orbital_markers(self, n, l, index):
        key = ("orbital_markers", n, l, index)

        if key in self.cache:
            return self.cache[key]

        positions = orbital_markers(
            n,
            l,
            self.cloud_points(n, l, index)
        )

        return self.register(
            key,
            name=f"{n}{ORBITAL_NAMES[l][index]} markers",
            geometry_type="orbital_markers",
            primitive="sphere_instances",
            parameters={
                "sphere_id": self.sphere_id,
                "capacity": 2,
                "schematic": True,
                "coordinate_system": "normalized"
            },
            vertices=positions
        )

    def nuclear_markers(self, protons, neutrons):
        key = (
            "nuclear_markers",
            protons,
            neutrons
        )

        if key in self.cache:
            return self.cache[key]

        positions, particle_types = nuclear_markers(
            protons, neutrons
        )

        return self.register(
            key,
            name=f"Nucleus {protons}-{neutrons}",
            geometry_type="nuclear_markers",
            primitive="sphere_instances",
            parameters={
                "sphere_id": self.sphere_id,
                "particle_types": particle_types,
                "schematic": True,
                "coordinate_system": "normalized_rms"
            },
            vertices=positions
        )

    def total_density(self, orbitals):
        occupied = occupied_orbitals(orbitals)

        if not occupied:
            return None

        key = (
            "total_density",
            electronic_signature(occupied)
        )

        if key in self.cache:
            return self.cache[key]

        if len(occupied) == 1:
            orbital = occupied[0]

            return self.register(
                key,
                name="Total electronic density",
                geometry_type="total_density",
                primitive="geometry_reference",
                parameters={
                    "geometry_id": orbital["surface_id"],
                    "scale": orbital["scale"],
                    "rotation": orbital["rotation"],
                    "use_phase": False,
                    "target_containment": SURFACE_PROBABILITY,
                    "coordinate_system": "angstrom"
                }
            )

        density = ElectronicDensity(occupied)

        extent = density.extent * 1.1

        if density.spherical:
            surfaces, metadata = radial_surfaces(
                density.radial_average,
                extent,
                density.minimum_scale,
                density.electrons
            )

            return self.register(
                key,
                name="Total electronic density",
                geometry_type="total_density",
                primitive="analytic_spheres",
                parameters={
                    "sphere_id": self.sphere_id,
                    "surfaces": surfaces,
                    "coordinate_system": "angstrom",
                    "target_containment": SURFACE_PROBABILITY,
                    **metadata
                }
            )

        vertices, normals, faces, metadata = (
            spatial_surface(
                density,
                extent,
                density.minimum_scale,
                density.electrons,
                budget=DENSITY_TRIANGLES
            )
        )

        return self.register(
            key,
            name="Total electronic density",
            geometry_type="total_density",
            primitive="triangles",
            parameters={
                "coordinate_system": "angstrom",
                "target_containment": SURFACE_PROBABILITY,
                **metadata
            },
            vertices=vertices,
            normals=normals,
            indices=faces
        )

    def atomic_fields(self, protons, orbitals):
        key = (
            "atomic_fields",
            protons,
            electronic_signature(orbitals)
        )

        if key in self.cache:
            return self.cache[key]

        parameters = build_compact_fields(
            protons,
            orbitals
        )

        return self.register(
            key,
            name="Compact atomic scalar fields",
            geometry_type="atomic_fields",
            primitive="radial_harmonics",
            parameters=parameters
        )