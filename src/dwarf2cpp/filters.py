import functools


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
