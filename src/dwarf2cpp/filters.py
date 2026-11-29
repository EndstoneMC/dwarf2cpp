import functools

from .models import Object


@functools.cache
def do_insert_name(tp: str | tuple[str, str], name: str):
    before, after = tp if isinstance(tp, tuple) else (tp, "")
    if not name:
        return before + after

    space = "" if before.endswith(("*", "&")) else " "
    return f"{before}{space}{name}{after}"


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
