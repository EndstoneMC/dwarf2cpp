#include "DWARFTypePrinter.h"

#include <llvm/DebugInfo/DWARF/DWARFContext.h>
#include <llvm/DebugInfo/DWARF/DWARFDie.h>
#include <llvm/DebugInfo/DWARF/DWARFTypeUnit.h>
#include <llvm/Demangle/Demangle.h>
#include <llvm/Demangle/ItaniumDemangle.h>
#include <llvm/Support/Allocator.h>

#include <nanobind/nanobind.h>
#include <nanobind/operators.h>
#include <nanobind/stl/function.h>
#include <nanobind/stl/optional.h>
#include <nanobind/stl/pair.h>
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
    using NameUnnamed = std::function<std::optional<std::string>(llvm::DWARFDie)>;

    explicit PyDWARFTypePrinter(NameUnnamed name_unnamed = {}) : os(buffer), printer(os) {
        printer.NameUnnamed = std::move(name_unnamed);
    }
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
    NameUnnamed &nameUnnamed() { return printer.NameUnnamed; }

private:
    std::string buffer;
    llvm::raw_string_ostream os;
    dwarf2cpp::DWARFTypePrinter<llvm::DWARFDie> printer;
};

int PyDWARFTypePrinterTraverse(PyObject *self, visitproc visit, void *arg) {
    Py_VISIT(Py_TYPE(self));
    if (!nb::inst_ready(self)) {
        return 0;
    }
    nb::handle name_unnamed = nb::find(nb::inst_ptr<PyDWARFTypePrinter>(self)->nameUnnamed());
    Py_VISIT(name_unnamed.ptr());
    return 0;
}

int PyDWARFTypePrinterClear(PyObject *self) {
    nb::inst_ptr<PyDWARFTypePrinter>(self)->nameUnnamed() = nullptr;
    return 0;
}

PyType_Slot PyDWARFTypePrinterSlots[] = {
    {Py_tp_traverse, reinterpret_cast<void *>(PyDWARFTypePrinterTraverse)},
    {Py_tp_clear, reinterpret_cast<void *>(PyDWARFTypePrinterClear)},
    {0, nullptr},
};

namespace {
namespace itanium = llvm::itanium_demangle;

struct FloatLayout {
    size_t exponent_bits;
    bool explicit_integer;
};

std::optional<FloatLayout> FloatFormat(size_t digits) {
    switch (digits) {
        case 8:
            return FloatLayout{8, false};
        case 16:
            return FloatLayout{11, false};
        case 20:
            return FloatLayout{15, true};
        case 32:
            return FloatLayout{15, false};
        default:
            return std::nullopt;
    }
}

std::string HexDigits(std::vector<bool> bits, bool integer) {
    bits.insert(integer ? bits.begin() : bits.end(), (4 - bits.size() % 4) % 4, false);
    std::string text;
    for (size_t i = 0; i < bits.size(); i += 4) {
        text += "0123456789abcdef"[bits[i] * 8 + bits[i + 1] * 4 + bits[i + 2] * 2 + bits[i + 3]];
    }
    size_t trim = integer ? text.find_first_not_of('0') : text.find_last_not_of('0');
    if (trim == std::string::npos) {
        return {};
    }
    return integer ? text.substr(trim) : text.substr(0, trim + 1);
}

std::string
HexFloatLiteral(std::string_view digits, std::string_view suffix, std::string_view builtin) {
    FloatLayout layout = *FloatFormat(digits.size());
    std::vector<bool> bits;
    for (char digit : digits) {
        unsigned value = digit <= '9' ? digit - '0' : digit - 'a' + 10;
        for (int bit = 3; bit >= 0; --bit) {
            bits.push_back((value >> bit) & 1);
        }
    }
    uint64_t exponent = 0;
    for (size_t i = 1; i <= layout.exponent_bits; ++i) {
        exponent = exponent * 2 + bits[i];
    }
    size_t fraction = 1 + layout.exponent_bits + (layout.explicit_integer ? 1 : 0);
    bool integer = layout.explicit_integer ? bits[fraction - 1] : exponent != 0;
    std::string mantissa = HexDigits({bits.begin() + fraction, bits.end()}, false);
    std::string sign = bits[0] ? "-" : "";
    if (exponent == (uint64_t{1} << layout.exponent_bits) - 1) {
        if (mantissa.empty()) {
            return sign + "__builtin_huge_val" + std::string(builtin) + "()";
        }
        std::string payload = HexDigits({bits.begin() + fraction + 1, bits.end()}, true);
        return sign + (bits[fraction] ? "__builtin_nan" : "__builtin_nans") + std::string(builtin)
               + "(\"" + (payload.empty() ? "" : "0x" + payload) + "\")";
    }
    if (!integer && mantissa.empty()) {
        return sign + "0x0p+0" + std::string(suffix);
    }
    int64_t bias = (int64_t{1} << (layout.exponent_bits - 1)) - 1;
    int64_t power = static_cast<int64_t>(std::max<uint64_t>(exponent, 1)) - bias;
    return sign + "0x" + (integer ? "1" : "0") + (mantissa.empty() ? "" : "." + mantissa) + "p"
           + (power >= 0 ? "+" : "") + std::to_string(power) + std::string(suffix);
}

class NodeAllocator {
public:
    void reset() { alloc_.Reset(); }

    template <typename T, typename... Args>
    T *makeNode(Args &&...args) {
        return new (alloc_.Allocate(sizeof(T), alignof(T))) T(std::forward<Args>(args)...);
    }

    void *allocateNodeArray(size_t size) {
        return alloc_.Allocate(sizeof(itanium::Node *) * size, alignof(itanium::Node *));
    }

private:
    llvm::BumpPtrAllocator alloc_;
};

class PatternParser : public itanium::AbstractManglingParser<PatternParser, NodeAllocator> {
    using Base = itanium::AbstractManglingParser<PatternParser, NodeAllocator>;

public:
    PatternParser(const std::string &mangled, const std::vector<std::string> &names)
        : Base(mangled.data(), mangled.data() + mangled.size()), names_(names) {}

    itanium::Node *parseTemplateParam() {
        const char *begin = First;
        itanium::Node *param = Base::parseTemplateParam();
        if (param == nullptr || HasIncompleteTemplateParameterTracking) {
            return param;
        }
        std::string_view text(begin, First - begin);
        if (text[1] == 'L') {
            return param;
        }
        size_t index = 0;
        if (text.size() > 2) {
            llvm::StringRef(text.data() + 1, text.size() - 2).getAsInteger(10, index);
            ++index;
        }
        bool forward = param->getKind() == itanium::Node::KForwardTemplateReference;
        bool looked_up
            = !TemplateParams.empty() && TemplateParams[0] && index < TemplateParams[0]->size();
        if (!forward && !looked_up) {
            return param;
        }
        if (index < names_.size()) {
            return make<itanium::NameType>(names_[index]);
        }
        return make<itanium::NameType>(text);
    }

    template <class Float>
    itanium::Node *parseFloatingLiteral() {
        const char *begin = First;
        while (First != Last
               && ((*First >= '0' && *First <= '9') || (*First >= 'a' && *First <= 'f'))) {
            ++First;
        }
        std::string_view digits(begin, First - begin);
        if (!FloatFormat(digits.size()) || !consumeIf('E')) {
            return nullptr;
        }
        return make<itanium::FloatLiteralImpl<Float>>(digits);
    }

private:
    const std::vector<std::string> &names_;
};

class DeclaratorBuffer : public itanium::OutputBuffer {
public:
    DeclaratorBuffer() = default;
    ~DeclaratorBuffer() override { std::free(getBuffer()); }

    std::string str() const { return std::string(std::string_view(*this)); }

    void printLeft(const itanium::Node &node) override {
        switch (node.getKind()) {
            case itanium::Node::KQualType:
                printQualTypeLeft(static_cast<const itanium::QualType &>(node));
                return;
            case itanium::Node::KPointerType: {
                const itanium::Node *pointee
                    = static_cast<const itanium::PointerType &>(node).getPointee();
                if (pointee->getKind() != itanium::Node::KObjCProtoName) {
                    printPointerLikeLeft(*pointee, "*");
                    return;
                }
                break;
            }
            case itanium::Node::KReferenceType:
                printReferenceLeft(static_cast<const itanium::ReferenceType &>(node));
                return;
            case itanium::Node::KFloatLiteral:
                printFloatLeft(static_cast<const itanium::FloatLiteral &>(node), "f", "f");
                return;
            case itanium::Node::KDoubleLiteral:
                printFloatLeft(static_cast<const itanium::DoubleLiteral &>(node), "", "");
                return;
            case itanium::Node::KLongDoubleLiteral:
                printFloatLeft(static_cast<const itanium::LongDoubleLiteral &>(node), "L", "l");
                return;
            default:
                break;
        }
        OutputBuffer::printLeft(node);
    }

    void printRight(const itanium::Node &node) override {
        if (node.getKind() != itanium::Node::KArrayType) {
            OutputBuffer::printRight(node);
            return;
        }
        static_cast<const itanium::ArrayType &>(node).match(
            [this](const itanium::Node *base, itanium::Node *dimension) {
                *this += "[";
                if (dimension != nullptr) {
                    dimension->print(*this);
                }
                *this += "]";
                printRight(*base);
            });
    }

private:
    bool needsSpace() const {
        return getCurrentPosition() != 0
               && std::string_view(" *&(").find(back()) == std::string_view::npos;
    }

    void printQualTypeLeft(const itanium::QualType &node) {
        const itanium::Node *base = node.getChild();
        while (base->getKind() == itanium::Node::KArrayType) {
            static_cast<const itanium::ArrayType *>(base)->match(
                [&base](const itanium::Node *element, itanium::Node *) { base = element; });
        }
        bool leading = base->getKind() != itanium::Node::KPointerType
                       && base->getKind() != itanium::Node::KPointerToMemberType;
        if (!leading) {
            printLeft(*node.getChild());
        }
        for (auto [qualifier, word] : {std::pair{itanium::QualConst, "const"},
                                       std::pair{itanium::QualVolatile, "volatile"},
                                       std::pair{itanium::QualRestrict, "__restrict"}}) {
            if ((node.getQuals() & qualifier) == 0) {
                continue;
            }
            if (leading) {
                *this += word;
                *this += " ";
            } else {
                if (needsSpace()) {
                    *this += " ";
                }
                *this += word;
            }
        }
        if (leading) {
            printLeft(*node.getChild());
        }
    }

    void printPointerLikeLeft(const itanium::Node &pointee, std::string_view symbol) {
        printLeft(pointee);
        if (needsSpace()) {
            *this += " ";
        }
        if (pointee.hasArray(*this) || pointee.hasFunction(*this)) {
            *this += "(";
        }
        *this += symbol;
    }

    void printReferenceLeft(const itanium::ReferenceType &node) {
        if (std::find(printing_.begin(), printing_.end(), &node) != printing_.end()) {
            return;
        }
        printing_.push_back(&node);
        auto [kind, pointee] = collapse(node);
        if (pointee != nullptr) {
            printPointerLikeLeft(*pointee, kind == itanium::ReferenceKind::LValue ? "&" : "&&");
        }
        printing_.pop_back();
    }

    template <class Literal>
    void printFloatLeft(const Literal &node, std::string_view suffix, std::string_view builtin) {
        node.match(
            [&](std::string_view digits) { *this += HexFloatLiteral(digits, suffix, builtin); });
    }

    std::pair<itanium::ReferenceKind, const itanium::Node *>
    collapse(const itanium::ReferenceType &node) {
        std::pair<itanium::ReferenceKind, const itanium::Node *> result;
        node.match([&result](const itanium::Node *pointee, itanium::ReferenceKind kind) {
            result = {kind, pointee};
        });
        std::vector<const itanium::Node *> chain;
        while (true) {
            const itanium::Node *syntax = result.second->getSyntaxNode(*this);
            if (syntax->getKind() != itanium::Node::KReferenceType) {
                break;
            }
            static_cast<const itanium::ReferenceType *>(syntax)->match(
                [&result](const itanium::Node *pointee, itanium::ReferenceKind kind) {
                    result = {std::min(result.first, kind), pointee};
                });
            chain.push_back(result.second);
            if (chain.size() > 1 && result.second == chain[(chain.size() - 1) / 2]) {
                result.second = nullptr;
                break;
            }
        }
        return result;
    }

    std::vector<const itanium::Node *> printing_;
};

using SplitType = std::pair<std::string, std::string>;

struct PatternParameter {
    SplitType type;
    bool is_pack = false;
    bool is_explicit_object = false;
};

struct FunctionPattern {
    std::string base_name;
    std::optional<SplitType> return_type;
    std::vector<PatternParameter> parameters;
    std::string qualifiers;
};

std::string PrintNode(const itanium::Node *node) {
    DeclaratorBuffer buffer;
    node->print(buffer);
    return buffer.str();
}

SplitType SplitNode(const itanium::Node *node) {
    DeclaratorBuffer before;
    before.printLeft(*node);
    DeclaratorBuffer after;
    after.printRight(*node);
    return {before.str(), after.str()};
}

const itanium::Node *UnqualifiedName(const itanium::Node *name) {
    while (true) {
        switch (name->getKind()) {
            case itanium::Node::KAbiTagAttr:
                name = static_cast<const itanium::AbiTagAttr *>(name)->Base;
                break;
            case itanium::Node::KModuleEntity:
                name = static_cast<const itanium::ModuleEntity *>(name)->Name;
                break;
            case itanium::Node::KNestedName:
                name = static_cast<const itanium::NestedName *>(name)->Name;
                break;
            case itanium::Node::KLocalName:
                name = static_cast<const itanium::LocalName *>(name)->Entity;
                break;
            case itanium::Node::KNameWithTemplateArgs:
                name = static_cast<const itanium::NameWithTemplateArgs *>(name)->Name;
                break;
            default:
                return name;
        }
    }
}

std::optional<FunctionPattern> DemangleFunctionPattern(const std::string &mangled,
                                                       const std::vector<std::string> &names) {
    PatternParser parser(mangled, names);
    const itanium::Node *root = parser.parse();
    if (root == nullptr || root->getKind() != itanium::Node::KFunctionEncoding) {
        return std::nullopt;
    }
    const auto *encoding = static_cast<const itanium::FunctionEncoding *>(root);
    FunctionPattern pattern;
    pattern.base_name = PrintNode(UnqualifiedName(encoding->getName()));
    if (encoding->getReturnType() != nullptr) {
        pattern.return_type = SplitNode(encoding->getReturnType());
    }
    for (const itanium::Node *param : encoding->getParams()) {
        PatternParameter parameter;
        if (param->getKind() == itanium::Node::KExplicitObjectParameter) {
            static_cast<const itanium::ExplicitObjectParameter *>(param)->match(
                [&param](const itanium::Node *base) { param = base; });
            parameter.is_explicit_object = true;
        }
        if (param->getKind() == itanium::Node::KParameterPackExpansion) {
            param = static_cast<const itanium::ParameterPackExpansion *>(param)->getChild();
            parameter.is_pack = true;
        }
        parameter.type = SplitNode(param);
        pattern.parameters.push_back(std::move(parameter));
    }
    if (encoding->getCVQuals() & itanium::QualConst) {
        pattern.qualifiers += " const";
    }
    if (encoding->getCVQuals() & itanium::QualVolatile) {
        pattern.qualifiers += " volatile";
    }
    if (encoding->getCVQuals() & itanium::QualRestrict) {
        pattern.qualifiers += " restrict";
    }
    if (encoding->getRefQual() == itanium::FrefQualLValue) {
        pattern.qualifiers += " &";
    } else if (encoding->getRefQual() == itanium::FrefQualRValue) {
        pattern.qualifiers += " &&";
    }
    return pattern;
}

std::optional<std::vector<std::string>> DemangleTemplateArguments(const std::string &mangled) {
    static const std::vector<std::string> no_names;
    PatternParser parser(mangled, no_names);
    const itanium::Node *name = parser.parse();
    if (name == nullptr) {
        return std::nullopt;
    }
    if (name->getKind() == itanium::Node::KFunctionEncoding) {
        name = static_cast<const itanium::FunctionEncoding *>(name)->getName();
    }
    while (true) {
        if (name->getKind() == itanium::Node::KAbiTagAttr) {
            name = static_cast<const itanium::AbiTagAttr *>(name)->Base;
        } else if (name->getKind() == itanium::Node::KModuleEntity) {
            name = static_cast<const itanium::ModuleEntity *>(name)->Name;
        } else if (name->getKind() == itanium::Node::KNestedName) {
            name = static_cast<const itanium::NestedName *>(name)->Name;
        } else if (name->getKind() == itanium::Node::KLocalName) {
            name = static_cast<const itanium::LocalName *>(name)->Entity;
        } else {
            break;
        }
    }
    if (name->getKind() != itanium::Node::KNameWithTemplateArgs) {
        return std::nullopt;
    }
    const itanium::Node *args
        = static_cast<const itanium::NameWithTemplateArgs *>(name)->TemplateArgs;
    itanium::NodeArray params;
    static_cast<const itanium::TemplateArgs *>(args)->match(
        [&params](itanium::NodeArray all, itanium::Node *) { params = all; });
    std::vector<std::string> arguments;
    for (const itanium::Node *param : params) {
        if (param->getKind() != itanium::Node::KTemplateArgumentPack) {
            arguments.push_back(PrintNode(param));
            continue;
        }
        for (const itanium::Node *element :
             static_cast<const itanium::TemplateArgumentPack *>(param)->getElements()) {
            arguments.push_back(PrintNode(element));
        }
    }
    return arguments;
}
} // namespace

NB_MODULE(_dwarf, m) {
    nb::enum_<llvm::dwarf::AccessAttribute>(m, "AccessAttribute", nb::is_arithmetic())
        .value("PUBLIC", llvm::dwarf::DW_ACCESS_public)
        .value("PROTECTED", llvm::dwarf::DW_ACCESS_protected)
        .value("PRIVATE", llvm::dwarf::DW_ACCESS_private);

    nb::enum_<llvm::dwarf::VirtualityAttribute>(m, "VirtualityAttribute", nb::is_arithmetic())
        .value("NONE", llvm::dwarf::DW_VIRTUALITY_none)
        .value("VIRTUAL", llvm::dwarf::DW_VIRTUALITY_virtual)
        .value("PURE_VIRTUAL", llvm::dwarf::DW_VIRTUALITY_pure_virtual);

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
        .def_prop_ro("version", &llvm::DWARFUnit::getVersion)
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
        })
        .def("as_unsigned_constant", [](const llvm::DWARFFormValue &self) -> uint64_t {
            if (auto u = self.getAsUnsignedConstant(); u) {
                return u.value();
            }
            throw nb::value_error("Invalid unsigned constant value");
        });

    nb::class_<PyDWARFTypePrinter>(m, "DWARFTypePrinter", nb::type_slots(PyDWARFTypePrinterSlots))
        .def(nb::init<PyDWARFTypePrinter::NameUnnamed>(), nb::arg("name_unnamed") = nb::none())
        .def("append_qualified_name", &PyDWARFTypePrinter::appendQualifiedName)
        .def("append_qualified_name_before", &PyDWARFTypePrinter::appendQualifiedNameBefore)
        .def("append_unqualified_name", &PyDWARFTypePrinter::appendUnqualifiedName,
             "Recursively append the DIE type name when applicable.")
        .def("append_unqualified_name_before", &PyDWARFTypePrinter::appendUnqualifiedNameBefore)
        .def("append_unqualified_name_after", &PyDWARFTypePrinter::appendUnqualifiedNameAfter)
        .def("append_scopes", &PyDWARFTypePrinter::appendScopes)
        .def("__str__", &PyDWARFTypePrinter::string);

    nb::class_<PatternParameter>(
        m,
        "PatternParameter",
        "A parameter of a FunctionPattern, with its type split before and after the name.")
        .def_ro("type", &PatternParameter::type)
        .def_ro("is_pack", &PatternParameter::is_pack)
        .def_ro("is_explicit_object", &PatternParameter::is_explicit_object);

    nb::class_<FunctionPattern>(
        m,
        "FunctionPattern",
        "A function's signature demangled with its template parameters left unsubstituted.")
        .def_ro("base_name", &FunctionPattern::base_name)
        .def_ro("return_type", &FunctionPattern::return_type)
        .def_ro("parameters", &FunctionPattern::parameters)
        .def_ro("qualifiers", &FunctionPattern::qualifiers);

    m.def("demangle_function_pattern",
          &DemangleFunctionPattern,
          nb::arg("mangled"),
          nb::arg("template_parameter_names"),
          R"doc(Demangle a function template specialization's linkage name to its pattern.

Each template parameter reference prints as the name at its index in
template_parameter_names, or as its mangling when the list is too short.
Types print as DWARFTypePrinter spells them, split into the text before and
after the declarator name.

Returns:
    The pattern, or None if the name does not demangle to a function.)doc");

    m.def("demangle_template_arguments",
          &DemangleTemplateArguments,
          nb::arg("mangled"),
          R"doc(Demangle the template arguments of a specialization's linkage name.

Each argument of the name's last component prints as DWARFTypePrinter spells
types, with the elements of a pack in its place and floating-point values as
hexadecimal literals.

Returns:
    The arguments, or None if the name does not demangle or has no template
    arguments.)doc");
}
