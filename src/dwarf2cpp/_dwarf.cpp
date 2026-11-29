#include <llvm/DebugInfo/DWARF/DWARFContext.h>
#include <llvm/DebugInfo/DWARF/DWARFDie.h>
#include <llvm/DebugInfo/DWARF/DWARFTypePrinter.h>
#include <llvm/DebugInfo/DWARF/DWARFTypeUnit.h>
#include <llvm/Demangle/Demangle.h>

#include <nanobind/nanobind.h>
#include <nanobind/operators.h>
#include <nanobind/stl/optional.h>
#include <nanobind/stl/string.h>
#include <nanobind/stl/vector.h>

namespace nb = nanobind;

namespace {
std::string ToString(llvm::dwarf::Attribute attr) {
    static const std::unordered_map<llvm::dwarf::Attribute, std::string> map = {
#define HANDLE_DW_AT(ID, NAME, VERSION, VENDOR) {llvm::dwarf::DW_AT_##NAME, "DW_AT_" #NAME},
#include "llvm/BinaryFormat/Dwarf.def"

#undef HANDLE_DW_AT
    };
    return map.at(attr);
}

llvm::dwarf::Attribute ToAttribute(const std::string &key) {
    static const std::unordered_map<std::string, llvm::dwarf::Attribute> map = {
#define HANDLE_DW_AT(ID, NAME, VERSION, VENDOR) {"DW_AT_" #NAME, llvm::dwarf::DW_AT_##NAME},
#include "llvm/BinaryFormat/Dwarf.def"

#undef HANDLE_DW_AT
    };
    return map.at(key);
}
} // namespace

class PyDWARFContext {
public:
    explicit PyDWARFContext(const std::string &path) {
        auto result = llvm::object::ObjectFile::createObjectFile(path);
        if (!result) {
            throw std::runtime_error(toString(result.takeError()));
        }
        object_ = std::move(*result);
        context_ = llvm::DWARFContext::create(*object_.getBinary());
    }

    [[nodiscard]] auto info_section_units() const {
        std::vector<llvm::DWARFUnit *> units;
        for (const auto &unit : context_->info_section_units()) {
            units.push_back(unit.get());
        }
        return units;
    }

    [[nodiscard]] auto types_section_units() const {
        std::vector<llvm::DWARFUnit *> units;
        for (const auto &unit : context_->types_section_units()) {
            units.push_back(unit.get());
        }
        return units;
    }

    [[nodiscard]] auto compile_units() const {
        std::vector<llvm::DWARFUnit *> units;
        for (const auto &unit : context_->compile_units()) {
            units.push_back(unit.get());
        }
        return units;
    }

    [[nodiscard]] auto getNumCompileUnits() const { return context_->getNumCompileUnits(); }

    [[nodiscard]] auto getNumTypeUnits() const { return context_->getNumTypeUnits(); }

    [[nodiscard]] auto getNumDWOCompileUnits() const { return context_->getNumDWOCompileUnits(); }

    [[nodiscard]] auto getNumDWOTypeUnits() const { return context_->getNumDWOTypeUnits(); }

    [[nodiscard]] auto getMaxVersion() const { return context_->getMaxVersion(); }

    [[nodiscard]] auto getMaxDWOVersion() const { return context_->getMaxDWOVersion(); }

    [[nodiscard]] auto isLittleEndian() const { return context_->isLittleEndian(); }

    [[nodiscard]] auto getCUAddrSize() const { return context_->getCUAddrSize(); }

private:
    llvm::object::OwningBinary<llvm::object::ObjectFile> object_;
    std::unique_ptr<llvm::DWARFContext> context_;
};

class PyDWARFTypePrinter {
public:
    PyDWARFTypePrinter() : os(buffer), printer(os) {}
    std::string string() {
        os.flush();
        return buffer;
    }
    auto appendQualifiedName(llvm::DWARFDie die) { printer.appendQualifiedName(die); }
    llvm::DWARFDie appendQualifiedNameBefore(llvm::DWARFDie die) {
        return printer.appendQualifiedNameBefore(die);
    }
    auto appendUnqualifiedName(llvm::DWARFDie die) { printer.appendUnqualifiedName(die); }
    auto appendUnqualifiedNameBefore(llvm::DWARFDie die) {
        return printer.appendUnqualifiedNameBefore(die);
    }
    auto appendUnqualifiedNameAfter(llvm::DWARFDie die, llvm::DWARFDie inner) {
        printer.appendUnqualifiedNameAfter(die, inner);
    }
    auto appendScopes(llvm::DWARFDie die) { printer.appendScopes(die); }

private:
    std::string buffer;
    llvm::raw_string_ostream os;
    llvm::DWARFTypePrinter<llvm::DWARFDie> printer;
};

NB_MODULE(_dwarf, m) {
    nb::enum_<llvm::dwarf::AccessAttribute>(m, "AccessAttribute", nb::is_arithmetic())
        .value("PUBLIC", llvm::dwarf::DW_ACCESS_public)
        .value("PROTECTED", llvm::dwarf::DW_ACCESS_protected)
        .value("PRIVATE", llvm::dwarf::DW_ACCESS_private);

    nb::enum_<llvm::dwarf::VirtualityAttribute>(m, "VirtualityAttribute", nb::is_arithmetic())
        .value("NONE", llvm::dwarf::DW_VIRTUALITY_none)
        .value("VIRTUAL", llvm::dwarf::DW_VIRTUALITY_virtual)
        .value("PURE_VIRTUAL", llvm::dwarf::DW_VIRTUALITY_pure_virtual);

    nb::enum_<llvm::dwarf::InlineAttribute>(m, "InlineAttribute", nb::is_arithmetic())
        .value("NOT_INLINED", llvm::dwarf::DW_INL_not_inlined)
        .value("INLINED", llvm::dwarf::DW_INL_inlined)
        .value("DECLARED_NOT_INLINED", llvm::dwarf::DW_INL_declared_not_inlined)
        .value("DECLARED_INLINED", llvm::dwarf::DW_INL_declared_inlined);

    nb::class_<PyDWARFContext>(
        m, "DWARFContext",
        "Top-level entity that deals with DWARF debug information parsing.")
        .def(nb::init<const std::string &>(), nb::arg("path"))
        .def_prop_ro("info_section_units",
                     &PyDWARFContext::info_section_units,
                     nb::rv_policy::reference_internal,
                     "Get units from .debug_info in this context.")
        .def_prop_ro("types_section_units",
                     &PyDWARFContext::types_section_units,
                     nb::rv_policy::reference_internal,
                     "Get units from .debug_types in this context.")
        .def_prop_ro("compile_units",
                     &PyDWARFContext::compile_units,
                     nb::rv_policy::reference_internal,
                     "Get compile units in this context.")
        .def_prop_ro("num_compile_units", &PyDWARFContext::getNumCompileUnits,
                     "Get the number of compile units in this context.")
        .def_prop_ro("num_type_units", &PyDWARFContext::getNumTypeUnits,
                     "Get the number of type units in this context.")
        .def_prop_ro("num_dwo_compile_units", &PyDWARFContext::getNumDWOCompileUnits,
                     "Get the number of compile units in the DWO context.")
        .def_prop_ro("num_dwo_type_units", &PyDWARFContext::getNumDWOTypeUnits,
                     "Get the number of type units in the DWO context.")
        .def_prop_ro("max_version", &PyDWARFContext::getMaxVersion)
        .def_prop_ro("max_dwo_version", &PyDWARFContext::getMaxDWOVersion)
        .def_prop_ro("is_little_endian", &PyDWARFContext::isLittleEndian)
        .def_prop_ro("cu_addr_size", &PyDWARFContext::getCUAddrSize,
                     "Get address size from CUs.");

    nb::class_<llvm::DWARFUnit>(m, "DWARFUnit")
        .def_prop_ro("offset", &llvm::DWARFUnit::getOffset)
        .def_prop_ro("length", &llvm::DWARFUnit::getLength)
        .def_prop_ro("is_type_unit", &llvm::DWARFUnit::isTypeUnit)
        .def_prop_ro("unit_die",
                     [](llvm::DWARFUnit &self) -> std::optional<llvm::DWARFDie> {
                         if (auto die = self.getUnitDIE(false); die.isValid()) {
                             return die;
                         }
                         return std::nullopt;
                     })
        .def_prop_ro("compilation_dir", &llvm::DWARFUnit::getCompilationDir);

    nb::class_<llvm::DWARFDie>(
        m, "DWARFDie",
        "Utility class that carries the DWARF compile/type unit and the debug "
        "info entry in an object.")
        .def_prop_ro("unit", &llvm::DWARFDie::getDwarfUnit)
        .def_prop_ro("offset", &llvm::DWARFDie::getOffset,
                     "Get the absolute offset into the debug info or types section.")
        .def_prop_ro(
            "tag", [](const llvm::DWARFDie &self) { return TagString(self.getTag()).str(); })
        .def_prop_ro("parent",
                     [](const llvm::DWARFDie &self) -> std::optional<llvm::DWARFDie> {
                         if (auto parent = self.getParent(); parent.isValid()) {
                             return parent;
                         }
                         return std::nullopt;
                     },
                     "Get the parent of this DIE object, or None if it has no parent.")
        .def_prop_ro("short_name",
                     [](const llvm::DWARFDie &self) {
                         return llvm::dwarf::toString(
                             self.findRecursively(llvm::dwarf::DW_AT_name), nullptr);
                     })
        .def_prop_ro("linkage_name",
                     [](const llvm::DWARFDie &self) {
                         return llvm::dwarf::toString(
                             self.findRecursively({llvm::dwarf::DW_AT_MIPS_linkage_name,
                                                   llvm::dwarf::DW_AT_linkage_name}),
                             nullptr);
                     })
        .def_prop_ro("decl_line",
                     [](const llvm::DWARFDie &self) {
                         return llvm::dwarf::toUnsigned(
                             self.findRecursively(llvm::dwarf::DW_AT_decl_line), 0);
                     })
        .def_prop_ro(
            "decl_file",
            [](const llvm::DWARFDie &self) -> std::optional<std::string> {
                if (auto form = self.findRecursively(llvm::dwarf::DW_AT_decl_file))
                    return form->getAsFile(
                        llvm::DILineInfoSpecifier::FileLineInfoKind::AbsoluteFilePath);
                return std::nullopt;
            })
        .def_prop_ro("attributes",
                     [](const llvm::DWARFDie &self) {
                         std::vector<llvm::DWARFAttribute> attrs;
                         for (const auto &attr : self.attributes()) {
                             attrs.emplace_back(attr);
                         }
                         return attrs;
                     },
                     "Get all attributes in the current DIE only.")
        .def_prop_ro("children",
                     [](const llvm::DWARFDie &self) {
                         std::vector<llvm::DWARFDie> children;
                         for (const auto &child : self.children()) {
                             if (child.isValid()) {
                                 children.emplace_back(child);
                             }
                         }
                         return children;
                     })
        .def("dump",
             [](const llvm::DWARFDie &self) {
                 std::string result;
                 llvm::raw_string_ostream os(result);
                 self.dump(os);
                 os.flush();
                 return result;
             },
             "Dump the DIE and all of its attributes.")
        .def("find",
             [](const llvm::DWARFDie &self, const std::string &attribute) {
                 return self.find(ToAttribute(attribute));
             },
             R"doc(Extract the specified attribute from this DIE.

Extracts the attribute value from this DIE only; it does not look for the value
in any DW_AT_specification or DW_AT_abstract_origin referenced DIEs.

Returns:
    The form value if the attribute was successfully extracted, otherwise None.)doc")
        .def("resolve_type_unit_reference",
             [](const llvm::DWARFDie &self) -> std::optional<llvm::DWARFDie> {
                 auto die = self.resolveTypeUnitReference();
                 if (!die.isValid()) {
                     return std::nullopt;
                 }
                 return die;
             })
        .def("__hash__", &llvm::DWARFDie::getOffset)
        .def(nb::self == nb::self);

    nb::class_<llvm::DWARFAttribute>(
        m, "DWARFAttribute",
        "Encapsulates a DWARF attribute value and all of the data required to "
        "describe the attribute value.")
        .def_ro("offset", &llvm::DWARFAttribute::Offset,
                "The debug info/types offset for this attribute.")
        .def_ro("byte_size", &llvm::DWARFAttribute::ByteSize,
                "The debug info/types section byte size of the data for this attribute.")
        .def_prop_ro("name",
                     [](const llvm::DWARFAttribute &self) { return ToString(self.Attr); })
        .def_ro("value", &llvm::DWARFAttribute::Value,
                "The form and value for this attribute.");

    nb::class_<llvm::DWARFFormValue>(m, "DWARFFormValue")
        .def_prop_ro("form",
                     [](const llvm::DWARFFormValue &self) {
                         return FormEncodingString(self.getForm()).str();
                     })
        .def("as_referenced_die",
             [](const llvm::DWARFFormValue &self) -> std::optional<llvm::DWARFDie> {
                 // getAttributeValueAsReferencedDie resolves using the form value's unit,
                 // so any DIE of that unit (here the unit DIE) yields the same result.
                 llvm::DWARFDie result = const_cast<llvm::DWARFUnit *>(self.getUnit())
                                             ->getUnitDIE()
                                             .getAttributeValueAsReferencedDie(self);
                 if (result.isValid()) {
                     return result;
                 }
                 return std::nullopt;
             })
        .def("as_string",
             [](const llvm::DWARFFormValue &self) -> std::string {
                 auto e = self.getAsCString();
                 if (e) {
                     return e.get();
                 }
                 std::string message = toString(e.takeError());
                 throw nb::value_error(message.c_str());
             })
        .def("as_section_offset",
             [](const llvm::DWARFFormValue &self) -> uint64_t {
                 if (auto offset = self.getAsSectionOffset(); offset) {
                     return offset.value();
                 }
                 throw nb::value_error("Invalid section offset value");
             })
        .def("as_block",
             [](const llvm::DWARFFormValue &self) -> nb::bytes {
                 if (auto block = self.getAsBlock(); block) {
                     return nb::bytes(block->data(), block->size());
                 }
                 throw nb::value_error("Invalid block value");
             })
        .def("as_constant", [](const llvm::DWARFFormValue &self) -> nb::int_ {
            if (auto s = self.getAsSignedConstant(); s) {
                return nb::int_(s.value());
            }
            if (auto u = self.getAsUnsignedConstant(); u) {
                return nb::int_(u.value());
            }
            throw nb::value_error("Invalid constant value");
        });

    nb::class_<PyDWARFTypePrinter>(m, "DWARFTypePrinter")
        .def(nb::init())
        .def("append_qualified_name", &PyDWARFTypePrinter::appendQualifiedName)
        .def("append_qualified_name_before", &PyDWARFTypePrinter::appendQualifiedNameBefore)
        .def("append_unqualified_name", &PyDWARFTypePrinter::appendUnqualifiedName,
             "Recursively append the DIE type name when applicable.")
        .def("append_unqualified_name_before", &PyDWARFTypePrinter::appendUnqualifiedNameBefore)
        .def("append_unqualified_name_after", &PyDWARFTypePrinter::appendUnqualifiedNameAfter)
        .def("append_scopes", &PyDWARFTypePrinter::appendScopes)
        .def("__str__", &PyDWARFTypePrinter::string);
}
