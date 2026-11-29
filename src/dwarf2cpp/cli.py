import logging
import re
from collections.abc import Callable
from pathlib import Path

import click
from jinja2 import Environment, FileSystemLoader
from tqdm import tqdm

from ._dwarf import DWARFContext
from .filters import do_access_runs, do_insert_name
from .models import Namespace, Object
from .visitor import Visitor

logging.basicConfig(level=logging.INFO)
logger = logging.getLogger("dwarf2cpp")


def switch_namespaces(env: Environment, opened: list[Namespace], chain: list[Namespace]) -> str:
    i = 0
    while i < len(opened) and i < len(chain):
        if (opened[i].name, opened[i].is_inline) != (chain[i].name, chain[i].is_inline):
            break
        i += 1

    closes = [env.get_template("namespace_close.jinja").render(ns=ns) for ns in reversed(opened[i:])]
    opens = [env.get_template("namespace_open.jinja").render(ns=ns) for ns in chain[i:]]
    return "".join(closes + opens)


def has_unlinked_type_units(ctx: DWARFContext) -> bool:
    starts = [(unit.is_type_unit, unit.offset) for unit in ctx.info_section_units + ctx.types_section_units]
    return len(set(starts)) < len(starts)


def unqualify(text: str, scope: str) -> str:
    return re.sub(rf"(?<![\w:]){re.escape(scope)}", "", text)


def drop_unnamed_namespaces(text: str) -> str:
    text = re.sub(r"^using \(anonymous namespace\)::", "using ::", text)
    return text.replace("(anonymous namespace)::", "")


def render_file(env: Environment, file: dict[int, list[Object]], cleanup: Callable[[str], str]) -> str:
    text = ""
    opened: list[Namespace] = []
    for _, objects in sorted(file.items()):
        objects = [obj for obj in objects if not obj.is_implicit]
        for i, obj in enumerate(objects):
            if i > 0:
                text += "\n" if obj.template or obj.kind == "template" or objects[i - 1].is_declaration else " "
            chain = obj.parent.chain if obj.parent else []
            text += switch_namespaces(env, opened, chain)
            opened = chain

            declaration = cleanup(env.get_template(f"{obj.kind}.jinja").render(obj=obj))
            if obj.parent and obj.kind != "imported_declaration":
                declaration = unqualify(declaration, cleanup(f"{obj.parent.qualified_name}::"))
            text += drop_unnamed_namespaces(declaration)
            text += ";" if i < len(objects) - 1 else ";\n"

    return text + switch_namespaces(env, opened, [])


@click.command()
@click.argument("path", type=click.Path(exists=True, path_type=Path))
@click.option("--base-dir", type=str, required=True, help="Base directory used during compilation.")
@click.option(
    "--output-path",
    "-o",
    type=click.Path(path_type=Path),
    default=None,
    help="Output directory for generated files. Defaults to 'out' inside the input file's directory.",
)
@click.option("--strict", is_flag=True, help="Raise on unhandled DWARF attributes and tags instead of logging them.")
def main(path: Path, base_dir: str, output_path: Path | None, strict: bool):
    output_path = output_path or (path.parent / "out")

    logger.info(f'Creating DWARF context for "{path.absolute()}"')
    ctx = DWARFContext(str(path))
    if has_unlinked_type_units(ctx):
        raise click.ClickException(
            "Type units in separate sections share DIE offsets, as in an object built with -fdebug-types-section "
            "and not yet linked. Link it first, for example with ld.lld -r --force-group-allocation."
        )
    visitor = Visitor(ctx, base_dir, strict)

    template_dir = Path(__file__).parent / "templates"
    env = Environment(loader=FileSystemLoader(template_dir), keep_trailing_newline=True)
    env.filters["insert_name"] = do_insert_name
    env.filters["access_runs"] = do_access_runs

    for rel_path, file in (pbar := tqdm(visitor.files)):
        result = render_file(env, file, visitor.type_names.cleanup)
        output_file = output_path / rel_path
        output_file.parent.mkdir(parents=True, exist_ok=True)
        with output_file.open("w", encoding="utf-8") as f:
            f.write(result)

        pbar.set_description_str(f"Generating file: {rel_path}")

    logger.info(f"Done! Files generated in: {output_path.absolute()}")
