import re

from functools import lru_cache
from mendeleev import element


SUBSHELL_LETTERS = "spdf"

ORBITAL_NAMES = {
    0: (
        "s",
    ),
    1: (
        "px",
        "py",
        "pz"
    ),
    2: (
        "dxy",
        "dyz",
        "dz2",
        "dxz",
        "dx2-y2"
    ),
    3: (
        "fz3",
        "fxz2",
        "fyz2",
        "fz(x2-y2)",
        "fxyz",
        "fx(x2-3y2)",
        "fy(3x2-y2)"
    )
}


NOBLE_GAS_CORES = {
    "He": "1s2",
    "Ne": "1s2 2s2 2p6",
    "Ar": "1s2 2s2 2p6 3s2 3p6",
    "Kr": (
        "1s2 2s2 2p6 3s2 3p6 "
        "3d10 4s2 4p6"
    ),
    "Xe": (
        "1s2 2s2 2p6 3s2 3p6 "
        "3d10 4s2 4p6 4d10 5s2 5p6"
    ),
    "Rn": (
        "1s2 2s2 2p6 3s2 3p6 "
        "3d10 4s2 4p6 4d10 5s2 5p6 "
        "4f14 5d10 6s2 6p6"
    )
}


CONFIGURATION_OVERRIDES = {
    (24, 0): "[Ar] 3d5 4s1",
    (24, 2): "[Ar] 3d4",
    (24, 3): "[Ar] 3d3",

    (25, 0): "[Ar] 3d5 4s2",
    (25, 2): "[Ar] 3d5",
    (25, 3): "[Ar] 3d4",

    (26, 0): "[Ar] 3d6 4s2",
    (26, 2): "[Ar] 3d6",
    (26, 3): "[Ar] 3d5",

    (27, 0): "[Ar] 3d7 4s2",
    (27, 2): "[Ar] 3d7",
    (27, 3): "[Ar] 3d6",

    (28, 0): "[Ar] 3d8 4s2",
    (28, 2): "[Ar] 3d8",

    (29, 0): "[Ar] 3d10 4s1",
    (29, 1): "[Ar] 3d10",
    (29, 2): "[Ar] 3d9",

    (30, 0): "[Ar] 3d10 4s2",
    (30, 2): "[Ar] 3d10"
}


SUPERSCRIPT_TRANSLATION = str.maketrans(
    "⁰¹²³⁴⁵⁶⁷⁸⁹",
    "0123456789"
)


CONFIGURATION_PATTERN = re.compile(
    r"(\d+)\s*([spdf])\s*(\d*)"
)


@lru_cache(maxsize=None)
def get_element(z):
    if not isinstance(z, int) or not 1 <= z <= 118:
        raise ValueError(
            f"Invalid atomic number: {z}"
        )

    return element(z)


def parse_configuration(text):
    if text is None:
        raise ValueError(
            "Missing electronic configuration"
        )

    text = str(text).strip()

    if text.lower() in ("", "none"):
        return {}

    text = text.translate(
        SUPERSCRIPT_TRANSLATION
    )

    text = text.replace(",", " ")
    text = text.replace(".", " ")
    text = text.replace("·", " ")

    def expand_core(match):
        symbol = match.group(1)

        if symbol not in NOBLE_GAS_CORES:
            raise ValueError(
                f"Unsupported noble gas core: {symbol}"
            )

        return (
            " "
            + NOBLE_GAS_CORES[symbol]
            + " "
        )

    text = re.sub(
        r"\[([A-Z][a-z]?)\]",
        expand_core,
        text
    )

    configuration = {}

    position = 0

    # Se conserva la separación entre subcapas.
    # El número de electrones es opcional.
    pattern = re.compile(
        r"(\d+)([spdf])(\d*)"
    )

    for match in pattern.finditer(text):
        separator = text[
            position:match.start()
        ]

        if separator.strip():
            raise ValueError(
                f"Unsupported configuration: {text}"
            )

        n = int(match.group(1))

        letter = match.group(2)

        l = SUBSHELL_LETTERS.index(
            letter
        )

        occupation = int(
            match.group(3) or "1"
        )

        if not 0 <= l < n:
            raise ValueError(
                f"Invalid subshell: {n}{letter}"
            )

        capacity = 2 * (2 * l + 1)

        if not 0 <= occupation <= capacity:
            raise ValueError(
                f"Invalid occupation: "
                f"{n}{letter}{occupation}"
            )

        key = (n, l)

        if key in configuration:
            raise ValueError(
                f"Duplicate subshell: {n}{letter}"
            )

        configuration[key] = occupation

        position = match.end()

    if text[position:].strip():
        raise ValueError(
            f"Unsupported configuration: {text}"
        )

    if not configuration:
        raise ValueError(
            f"Empty electronic configuration: {text}"
        )

    return dict(
        sorted(configuration.items())
    )


def validate_configuration(
    configuration,
    expected_electrons
):
    total = 0

    for (n, l), occupation in configuration.items():
        if not 0 <= l < n:
            raise ValueError(
                f"Invalid quantum numbers: "
                f"n={n}, l={l}"
            )

        if l >= len(SUBSHELL_LETTERS):
            raise ValueError(
                f"Unsupported angular momentum: {l}"
            )

        capacity = 2 * (2 * l + 1)

        if not 0 <= occupation <= capacity:
            raise ValueError(
                f"Invalid subshell occupation: "
                f"n={n}, l={l}, e={occupation}"
            )

        total += occupation

    if total != expected_electrons:
        raise ValueError(
            "Electronic configuration mismatch: "
            f"expected={expected_electrons}, "
            f"actual={total}"
        )


@lru_cache(maxsize=None)
def neutral_configuration(z):
    if (z, 0) in CONFIGURATION_OVERRIDES:
        text = CONFIGURATION_OVERRIDES[
            (z, 0)
        ]

    else:
        text = get_element(z).econf

    configuration = parse_configuration(
        text
    )

    validate_configuration(
        configuration,
        z
    )

    return tuple(
        sorted(configuration.items())
    )


def aufbau_order():
    subshells = [
        (n, l)
        for n in range(1, 9)
        for l in range(
            min(n, len(SUBSHELL_LETTERS))
        )
    ]

    return sorted(
        subshells,
        key=lambda key: (
            key[0] + key[1],
            key[0]
        )
    )


AUFBAU_ORDER = aufbau_order()


def ionic_configuration(
    neutral,
    charge
):
    configuration = dict(neutral)

    if charge > 0:
        remaining = charge

        while remaining > 0:
            occupied = [
                key
                for key, occupation
                in configuration.items()
                if occupation > 0
            ]

            if not occupied:
                raise ValueError(
                    "Cannot remove additional electrons"
                )

            target = max(
                occupied,
                key=lambda key: (
                    key[0],
                    key[1]
                )
            )

            removed = min(
                remaining,
                configuration[target]
            )

            configuration[target] -= removed
            remaining -= removed

    elif charge < 0:
        remaining = -charge

        for n, l in AUFBAU_ORDER:
            if remaining == 0:
                break

            key = (n, l)

            occupation = configuration.get(
                key,
                0
            )

            capacity = 2 * (2 * l + 1)

            available = (
                capacity - occupation
            )

            if available <= 0:
                continue

            added = min(
                remaining,
                available
            )

            configuration[key] = (
                occupation + added
            )

            remaining -= added

        if remaining > 0:
            raise ValueError(
                "Insufficient supported subshells"
            )

    return configuration


def get_configuration(z, charge=0):
    if not isinstance(charge, int):
        raise ValueError(
            f"Invalid charge: {charge}"
        )

    if not isinstance(z, int) or not 1 <= z <= 118:
        raise ValueError(
            f"Invalid atomic number: {z}"
        )

    expected = z - charge

    if expected < 0:
        raise ValueError(
            f"Invalid ionic charge: Z={z}, q={charge}"
        )

    neutral = dict(
        neutral_configuration(z)
    )

    if (z, charge) in CONFIGURATION_OVERRIDES:
        configuration = parse_configuration(
            CONFIGURATION_OVERRIDES[
                (z, charge)
            ]
        )

    elif charge == 0:
        configuration = dict(neutral)

    else:
        configuration = ionic_configuration(
            neutral,
            charge
        )

    # Conserva las subcapas de referencia del átomo
    # neutro, incluso cuando el ion las deja vacías.
    for key in neutral:
        configuration.setdefault(
            key,
            0
        )

    configuration = dict(
        sorted(configuration.items())
    )

    validate_configuration(
        configuration,
        expected
    )

    return configuration


def effective_charge(
    z,
    configuration,
    target_n,
    target_l
):
    if not 0 <= target_l < target_n:
        raise ValueError(
            "Invalid target quantum numbers"
        )

    shielding = 0.0

    target = (
        target_n,
        target_l
    )

    for (n, l), occupation in configuration.items():
        count = occupation

        if (n, l) == target and count > 0:
            count -= 1

        if count <= 0:
            continue

        coefficient = 0.0

        if target_l <= 1:
            if n == target_n and l <= 1:
                coefficient = (
                    0.30
                    if target_n == 1
                    else 0.35
                )

            elif n == target_n - 1:
                coefficient = 0.85

            elif n <= target_n - 2:
                coefficient = 1.0

        else:
            if n == target_n and l == target_l:
                coefficient = 0.35

            elif n < target_n:
                coefficient = 1.0

            elif n == target_n and l < target_l:
                coefficient = 1.0

        shielding += (
            coefficient * count
        )

    zeff = float(
        z - shielding
    )

    if zeff <= 0.0:
        raise ValueError(
            "Invalid effective nuclear charge: "
            f"Z={z}, "
            f"n={target_n}, "
            f"l={target_l}, "
            f"Zeff={zeff}"
        )

    return zeff


def orbital_occupations(l, occupation):
    if not 0 <= l < len(SUBSHELL_LETTERS):
        raise ValueError(
            f"Unsupported angular momentum: {l}"
        )

    degeneracy = 2 * l + 1

    capacity = 2 * degeneracy

    if not 0 <= occupation <= capacity:
        raise ValueError(
            f"Invalid occupation: {occupation}"
        )

    occupations = [
        0
        for _ in range(degeneracy)
    ]

    # Primera ocupación: regla de Hund.
    first_pass = min(
        occupation,
        degeneracy
    )

    for index in range(first_pass):
        occupations[index] = 1

    # Segunda ocupación: apareamiento.
    second_pass = max(
        0,
        occupation - degeneracy
    )

    for index in range(second_pass):
        occupations[index] = 2

    return occupations