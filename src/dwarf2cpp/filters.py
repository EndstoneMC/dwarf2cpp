import functools

from .models import Object


@functools.cache
def do_insert_name(tp: str | tuple[str, str], name: str):
    if isinstance(tp, tuple):
        if not name:
            return "".join(tp)

        if tp[0].endswith("*") and tp[1].startswith(")"):  # do not add space if pointer to (member) function
            return f"{tp[0]}{name}{tp[1]}"

        return f"{tp[0]} {name}{tp[1]}"

    if not name:
        return tp

    return f"{tp} {name}"


def do_access_runs(members: list[Object]) -> list[tuple[str, list[Object]]]:
    runs = []
    for member in members:
        if member.is_implicit:
            continue

        access = member.access.name.lower()
        if runs and runs[-1][0] == access:
            runs[-1][1].append(member)
        else:
            runs.append((access, [member]))

    return runs
