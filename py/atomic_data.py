import csv
import json
import re
from pathlib import Path
from functools import lru_cache

from mendeleev import element


# ============================================================
# 1. CONFIGURACIÓN
# ============================================================

OUTPUT_DIR = Path(__file__).resolve().parent / "data"

EXPECTED_SPECIES = 70
EXPECTED_ELEMENTS = 30
EXPECTED_COLUMNS = 21


# ============================================================
# 2. CATÁLOGO DE ESPECIES ATÓMICAS
# ============================================================
#
# Formato:
# (
#     número atómico Z,
#     número másico A,
#     carga eléctrica,
#     nombre común
# )
#

SPECIES = [
    (1, 1, 0, "Protio"),
    (1, 1, 1, "Protón"),
    (1, 1, -1, "Hidruro"),
    (1, 2, 0, "Deuterio"),
    (1, 3, 0, "Tritio"),

    (2, 3, 0, "Helio-3"),
    (2, 4, 0, "Helio-4"),

    (3, 7, 0, "Litio-7"),
    (3, 7, 1, "Catión litio"),

    (4, 9, 0, "Berilio-9"),
    (4, 9, 2, "Catión berilio"),

    (5, 11, 0, "Boro-11"),

    (6, 12, 0, "Carbono-12"),
    (6, 12, -1, "Anión carbono"),
    (6, 13, 0, "Carbono-13"),
    (6, 14, 0, "Carbono-14"),

    (7, 14, 0, "Nitrógeno-14"),
    (7, 15, 0, "Nitrógeno-15"),

    (8, 16, 0, "Oxígeno-16"),
    (8, 16, -1, "Anión oxígeno"),
    (8, 17, 0, "Oxígeno-17"),
    (8, 18, 0, "Oxígeno-18"),

    (9, 19, 0, "Flúor-19"),
    (9, 19, -1, "Fluoruro"),

    (10, 20, 0, "Neón-20"),

    (11, 23, 0, "Sodio-23"),
    (11, 23, 1, "Catión sodio"),

    (12, 24, 0, "Magnesio-24"),
    (12, 24, 2, "Catión magnesio"),

    (13, 27, 0, "Aluminio-27"),
    (13, 27, 3, "Catión aluminio"),

    (14, 28, 0, "Silicio-28"),

    (15, 31, 0, "Fósforo-31"),
    (15, 31, -1, "Anión fósforo"),

    (16, 32, 0, "Azufre-32"),
    (16, 32, -1, "Anión azufre"),
    (16, 34, 0, "Azufre-34"),

    (17, 35, 0, "Cloro-35"),
    (17, 35, -1, "Cloruro"),
    (17, 37, 0, "Cloro-37"),

    (18, 40, 0, "Argón-40"),

    (19, 39, 0, "Potasio-39"),
    (19, 39, 1, "Catión potasio"),

    (20, 40, 0, "Calcio-40"),
    (20, 40, 2, "Catión calcio"),

    (24, 52, 0, "Cromo-52"),
    (24, 52, 2, "Cromo II"),
    (24, 52, 3, "Cromo III"),

    (25, 55, 0, "Manganeso-55"),
    (25, 55, 2, "Manganeso II"),
    (25, 55, 3, "Manganeso III"),

    (26, 56, 0, "Hierro-56"),
    (26, 56, 2, "Ion ferroso"),
    (26, 56, 3, "Ion férrico"),

    (27, 59, 0, "Cobalto-59"),
    (27, 59, 2, "Cobalto II"),
    (27, 59, 3, "Cobalto III"),

    (28, 58, 0, "Níquel-58"),
    (28, 58, 2, "Níquel II"),

    (29, 63, 0, "Cobre-63"),
    (29, 63, 1, "Ion cuproso"),
    (29, 63, 2, "Ion cúprico"),

    (30, 64, 0, "Zinc-64"),
    (30, 64, 2, "Catión zinc"),

    (34, 80, 0, "Selenio-80"),
    (34, 80, -1, "Anión selenio"),

    (35, 79, 0, "Bromo-79"),
    (35, 79, -1, "Bromuro"),

    (53, 127, 0, "Yodo-127"),
    (53, 127, -1, "Yoduro"),
]


# ============================================================
# 3. NOMBRES DE LOS ELEMENTOS
# ============================================================

ELEMENT_NAMES = {
    1: "Hidrógeno",
    2: "Helio",
    3: "Litio",
    4: "Berilio",
    5: "Boro",
    6: "Carbono",
    7: "Nitrógeno",
    8: "Oxígeno",
    9: "Flúor",
    10: "Neón",
    11: "Sodio",
    12: "Magnesio",
    13: "Aluminio",
    14: "Silicio",
    15: "Fósforo",
    16: "Azufre",
    17: "Cloro",
    18: "Argón",
    19: "Potasio",
    20: "Calcio",
    24: "Cromo",
    25: "Manganeso",
    26: "Hierro",
    27: "Cobalto",
    28: "Níquel",
    29: "Cobre",
    30: "Zinc",
    34: "Selenio",
    35: "Bromo",
    53: "Yodo",
}


# ============================================================
# 4. CONFIGURACIONES ELECTRÓNICAS IÓNICAS
# ============================================================
#
# Se almacenan explícitamente para evitar aplicar reglas
# generales de ionización a los metales de transición.
#

ION_CONFIGURATIONS = {
    (1, 1): "",
    (1, -1): "1s2",

    (3, 1): "[He]",
    (4, 2): "[He]",

    (6, -1): "[He] 2s2 2p3",
    (8, -1): "[He] 2s2 2p5",
    (9, -1): "[Ne]",

    (11, 1): "[Ne]",
    (12, 2): "[Ne]",
    (13, 3): "[Ne]",

    (15, -1): "[Ne] 3s2 3p4",
    (16, -1): "[Ne] 3s2 3p5",
    (17, -1): "[Ar]",

    (19, 1): "[Ar]",
    (20, 2): "[Ar]",

    (24, 2): "[Ar] 3d4",
    (24, 3): "[Ar] 3d3",

    (25, 2): "[Ar] 3d5",
    (25, 3): "[Ar] 3d4",

    (26, 2): "[Ar] 3d6",
    (26, 3): "[Ar] 3d5",

    (27, 2): "[Ar] 3d7",
    (27, 3): "[Ar] 3d6",

    (28, 2): "[Ar] 3d8",

    (29, 1): "[Ar] 3d10",
    (29, 2): "[Ar] 3d9",

    (30, 2): "[Ar] 3d10",

    (34, -1): "[Ar] 3d10 4s2 4p5",
    (35, -1): "[Kr]",
    (53, -1): "[Kr] 4d10 5s2 5p6",
}


# ============================================================
# 5. CONSTANTES ELECTRÓNICAS
# ============================================================

NOBLE_GAS_CORES = {
    "[He]": "1s2",

    "[Ne]": "1s2 2s2 2p6",

    "[Ar]": "1s2 2s2 2p6 3s2 3p6",

    "[Kr]": "1s2 2s2 2p6 3s2 3p6 3d10 4s2 4p6",
}

ORBITALS_PER_SUBSHELL = {
    "s": 1,
    "p": 3,
    "d": 5,
    "f": 7,
}

ANGULAR_QUANTUM_NUMBER = {
    "s": 0,
    "p": 1,
    "d": 2,
    "f": 3,
}

SUPERSCRIPT = str.maketrans(
    "0123456789+-",
    "⁰¹²³⁴⁵⁶⁷⁸⁹⁺⁻",
)


# ============================================================
# 6. COLUMNAS DE LA TABLA
# ============================================================

COLUMNS = [
    "species_id",
    "name",
    "common_name",
    "symbol",
    "atomic_number",
    "mass_number",
    "charge",
    "protons",
    "neutrons",
    "electrons",
    "neutral_isotope_mass",
    "electron_configuration",
    "shell_count",
    "subshell_count",
    "orbital_count",
    "unpaired_electrons",
    "electronic_state",
    "electronic_spin",
    "nuclear_state",
    "nuclear_spin",
    "nuclear_stability",
]


# ============================================================
# 7. CONSULTA DE MENDELEEV
# ============================================================

@lru_cache(maxsize=None)
def get_element(Z):
    """
    Consulta un elemento químico.

    La caché evita consultar repetidamente el mismo elemento
    cuando existen varios isótopos o estados de ionización.
    """

    return element(Z)


@lru_cache(maxsize=None)
def get_isotope(Z, A):
    """Obtiene un isótopo específico de Mendeleev."""

    chemical_element = get_element(Z)

    for isotope in chemical_element.isotopes:

        if isotope.mass_number == A:

            return isotope

    raise ValueError(
        f"Isótopo no encontrado: Z={Z}, A={A}"
    )


# ============================================================
# 8. PROPIEDADES NUCLEARES
# ============================================================

def parse_nuclear_spin(value):
    """
    Convierte el espín nuclear a un número decimal.

    Ejemplos:
        "1/2" -> 0.5
        "3/2" -> 1.5
        "0"   -> 0.0
    """

    if value is None:

        raise ValueError("Espín nuclear no disponible.")

    text = str(value).strip()

    if "/" in text:

        numerator, denominator = text.split("/")

        return float(numerator) / float(denominator)

    return float(text)


def get_nuclear_properties(Z, A):
    """Extrae las propiedades isotópicas tabuladas."""

    isotope = get_isotope(Z, A)

    if isotope.mass is None:

        raise ValueError(
            f"Masa isotópica no disponible: Z={Z}, A={A}"
        )

    if isotope.is_radioactive is None:

        raise ValueError(
            f"Estabilidad nuclear no disponible: Z={Z}, A={A}"
        )

    return {
        "neutral_isotope_mass": float(isotope.mass),

        "nuclear_spin": parse_nuclear_spin(isotope.spin),

        "nuclear_stability": not bool(isotope.is_radioactive),
    }


# ============================================================
# 9. CONFIGURACIÓN ELECTRÓNICA
# ============================================================

def expand_configuration(configuration):
    """Expande las configuraciones abreviadas."""

    for core, expanded in NOBLE_GAS_CORES.items():

        configuration = configuration.replace(
            core,
            expanded,
        )

    return configuration.strip()


def parse_configuration(configuration):
    """Convierte una configuración en subniveles y ocupaciones."""

    configuration = expand_configuration(configuration)

    if not configuration:

        return {}

    subshells = {}

    for token in configuration.split():

        match = re.fullmatch(
            r"(\d+)([spdf])(\d*)",
            token,
        )

        if match is None:

            raise ValueError(
                f"Configuración inválida: {token}"
            )

        n = int(match.group(1))

        subshell = match.group(2)

        occupation = int(match.group(3) or "1")

        l = ANGULAR_QUANTUM_NUMBER[subshell]

        capacity = 2 * ORBITALS_PER_SUBSHELL[subshell]

        if not 0 <= l < n:

            raise ValueError(
                f"Subnivel inválido: {token}"
            )

        if not 1 <= occupation <= capacity:

            raise ValueError(
                f"Ocupación inválida: {token}"
            )

        key = (n, subshell)

        if key in subshells:

            raise ValueError(
                f"Subnivel duplicado: {token}"
            )

        subshells[key] = occupation

    return subshells


def get_electron_configuration(Z, charge):
    """Consulta la configuración electrónica correspondiente."""

    if charge == 0:

        configuration = get_element(Z).econf

    else:

        configuration = ION_CONFIGURATIONS[(Z, charge)]

    return parse_configuration(configuration)


def configuration_to_string(configuration):
    """Ordena y convierte la configuración a texto."""

    ordered = sorted(
        configuration.items(),
        key=lambda item: (
            item[0][0],
            ANGULAR_QUANTUM_NUMBER[item[0][1]],
        ),
    )

    if not ordered:

        return "none"

    return " ".join(
        f"{n}{subshell}{occupation}"
        for (n, subshell), occupation in ordered
    )


# ============================================================
# 10. PROPIEDADES ELECTRÓNICAS DERIVADAS
# ============================================================

def get_electronic_properties(Z, charge):
    """
    Obtiene propiedades electrónicas a partir de la
    configuración fundamental.

    No calcula funciones de onda, radios ni cargas efectivas.
    """

    configuration = get_electron_configuration(
        Z,
        charge,
    )

    electrons = Z - charge

    configuration_electrons = sum(
        configuration.values()
    )

    if configuration_electrons != electrons:

        raise ValueError(
            f"Configuración inconsistente: "
            f"Z={Z}, carga={charge}, "
            f"esperados={electrons}, "
            f"encontrados={configuration_electrons}"
        )

    occupied_shells = {
        n
        for n, subshell in configuration
    }

    occupied_orbitals = 0

    unpaired_electrons = 0

    for (_, subshell), occupation in configuration.items():

        degeneracy = ORBITALS_PER_SUBSHELL[subshell]

        occupied_orbitals += min(
            occupation,
            degeneracy,
        )

        unpaired_electrons += min(
            occupation,
            2 * degeneracy - occupation,
        )

    return {
        "electron_configuration":
            configuration_to_string(configuration),

        "shell_count": len(occupied_shells),

        "subshell_count": len(configuration),

        "orbital_count": occupied_orbitals,

        "unpaired_electrons": unpaired_electrons,

        "electronic_state": (
            "ground_state"
            if electrons > 0
            else "not_applicable"
        ),

        "electronic_spin": unpaired_electrons / 2.0,
    }


# ============================================================
# 11. SÍMBOLO ATÓMICO
# ============================================================

def generate_symbol(symbol, A, charge):
    """Genera el símbolo isotópico de la especie."""

    isotope = str(A).translate(SUPERSCRIPT)

    if charge == 0:

        return isotope + symbol

    magnitude = (
        str(abs(charge))
        if abs(charge) > 1
        else ""
    )

    sign = "+" if charge > 0 else "-"

    ionic_charge = (
        magnitude + sign
    ).translate(SUPERSCRIPT)

    return isotope + symbol + ionic_charge


# ============================================================
# 12. CONSTRUCCIÓN DE UNA FILA
# ============================================================

def generate_species(species_id, Z, A, charge, common_name):

    chemical_element = get_element(Z)

    element_name = ELEMENT_NAMES[Z]

    nuclear = get_nuclear_properties(Z, A)

    electronic = get_electronic_properties(Z, charge)

    charge_description = (
        "neutro"
        if charge == 0
        else f"carga {charge:+d}"
    )

    species = {
        "species_id": species_id,

        "name": (
            f"{element_name}-{A} ({charge_description})"
        ),

        "common_name": common_name,

        "symbol": generate_symbol(
            chemical_element.symbol,
            A,
            charge,
        ),

        "atomic_number": Z,

        "mass_number": A,

        "charge": charge,

        "protons": Z,

        "neutrons": A - Z,

        "electrons": Z - charge,

        "neutral_isotope_mass":
            nuclear["neutral_isotope_mass"],

        "electron_configuration":
            electronic["electron_configuration"],

        "shell_count":
            electronic["shell_count"],

        "subshell_count":
            electronic["subshell_count"],

        "orbital_count":
            electronic["orbital_count"],

        "unpaired_electrons":
            electronic["unpaired_electrons"],

        "electronic_state":
            electronic["electronic_state"],

        "electronic_spin":
            electronic["electronic_spin"],

        "nuclear_state": "ground_state",

        "nuclear_spin":
            nuclear["nuclear_spin"],

        "nuclear_stability":
            nuclear["nuclear_stability"],
    }

    return species


# ============================================================
# 13. CONSTRUCCIÓN DE LA TABLA
# ============================================================

def generate_dataset():

    dataset = []

    for species_id, specification in enumerate(
        SPECIES,
        start=1,
    ):

        Z, A, charge, common_name = specification

        species = generate_species(
            species_id,
            Z,
            A,
            charge,
            common_name,
        )

        dataset.append(species)

        print(
            f"[{species_id:02d}/{EXPECTED_SPECIES}] "
            f"{species['symbol']} - {common_name}"
        )

    return dataset


# ============================================================
# 14. VALIDACIÓN
# ============================================================

def validate_dataset(dataset):

    if len(dataset) != EXPECTED_SPECIES:

        raise ValueError(
            f"Número de especies incorrecto: {len(dataset)}"
        )

    if len(COLUMNS) != EXPECTED_COLUMNS:

        raise ValueError("Número de columnas incorrecto.")

    identities = set()

    elements = set()

    for species in dataset:

        symbol = species["symbol"]

        if list(species.keys()) != COLUMNS:

            raise ValueError(
                f"Esquema incorrecto: {symbol}"
            )

        # No se permiten valores faltantes.

        for column, value in species.items():

            if value is None or value == "":

                raise ValueError(
                    f"Valor faltante: {symbol}, {column}"
                )

        Z = species["atomic_number"]

        A = species["mass_number"]

        charge = species["charge"]

        protons = species["protons"]

        neutrons = species["neutrons"]

        electrons = species["electrons"]

        if Z != protons:

            raise ValueError(
                f"Número atómico inconsistente: {symbol}"
            )

        if A != protons + neutrons:

            raise ValueError(
                f"Número másico inconsistente: {symbol}"
            )

        if charge != protons - electrons:

            raise ValueError(
                f"Carga inconsistente: {symbol}"
            )

        if min(protons, neutrons, electrons) < 0:

            raise ValueError(
                f"Composición inválida: {symbol}"
            )

        if species["neutral_isotope_mass"] <= 0:

            raise ValueError(
                f"Masa inválida: {symbol}"
            )

        if not (
            0 <= species["unpaired_electrons"] <= electrons
        ):

            raise ValueError(
                f"Ocupación electrónica inválida: {symbol}"
            )

        identity = (Z, A, charge)

        if identity in identities:

            raise ValueError(
                f"Especie duplicada: {symbol}"
            )

        identities.add(identity)

        elements.add(Z)

    if len(elements) != EXPECTED_ELEMENTS:

        raise ValueError(
            "Número de elementos químicos incorrecto."
        )

    neutrals = sum(
        species["charge"] == 0
        for species in dataset
    )

    cations = sum(
        species["charge"] > 0
        for species in dataset
    )

    anions = sum(
        species["charge"] < 0
        for species in dataset
    )

    if (neutrals, cations, anions) != (40, 20, 10):

        raise ValueError(
            "Distribución de especies incorrecta."
        )


# ============================================================
# 15. EXPORTACIÓN CSV
# ============================================================

def export_csv(dataset):

    path = OUTPUT_DIR / "atomic_species.csv"

    with path.open(
        "w",
        encoding="utf-8-sig",
        newline="",
    ) as file:

        writer = csv.DictWriter(
            file,
            fieldnames=COLUMNS,
        )

        writer.writeheader()

        writer.writerows(dataset)

    return path


# ============================================================
# 16. EXPORTACIÓN JSON
# ============================================================

def export_json(dataset):

    path = OUTPUT_DIR / "atomic_species.json"

    with path.open(
        "w",
        encoding="utf-8",
    ) as file:

        json.dump(
            dataset,
            file,
            indent=4,
            ensure_ascii=False,
            allow_nan=False,
        )

    return path


# ============================================================
# 17. FUNCIÓN PRINCIPAL
# ============================================================

def main():

    print("=" * 60)
    print("ATOMIC SPECIES DATABASE")
    print("=" * 60)

    dataset = generate_dataset()

    validate_dataset(dataset)

    OUTPUT_DIR.mkdir(
        parents=True,
        exist_ok=True,
    )

    csv_path = export_csv(dataset)

    json_path = export_json(dataset)

    print()
    print("=" * 60)
    print("RESULTADOS")
    print("=" * 60)

    print(f"Especies atómicas:    {len(dataset)}")
    print(f"Elementos químicos:   {EXPECTED_ELEMENTS}")
    print(f"Columnas:             {len(COLUMNS)}")
    print(f"Especies neutras:     40")
    print(f"Cationes:             20")
    print(f"Aniones:              10")
    print(f"Valores faltantes:    0")

    print("-" * 60)

    print(f"CSV:  {csv_path}")
    print(f"JSON: {json_path}")

    print("=" * 60)


if __name__ == "__main__":

    main()