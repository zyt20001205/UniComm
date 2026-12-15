pragma Singleton

import QtQml

import UniComm

QtObject {
    function icon(kind: int): string {
        switch (kind) {
            case LspSymbolKind.File:
                return "qrc:/icon/symbolFile.svg"
            case LspSymbolKind.Module:
                return "qrc:/icon/symbolPackage.svg"
            case LspSymbolKind.Namespace:
                return "qrc:/icon/symbolNamespace.svg"
            case LspSymbolKind.Package:
                return "qrc:/icon/symbolPackage.svg"
            case LspSymbolKind.Class:
                return "qrc:/icon/symbolClass.svg"
            case LspSymbolKind.Method:
                return "qrc:/icon/symbolMethod.svg"
            case LspSymbolKind.Property:
            case LspSymbolKind.Field:
                return "qrc:/icon/symbolField.svg"
            case LspSymbolKind.Constructor:
                return "qrc:/icon/symbolMethod.svg"
            case LspSymbolKind.Enum:
                return "qrc:/icon/symbolEnum.svg"
            case LspSymbolKind.Interface:
                return "qrc:/icon/symbolInterface.svg"
            case LspSymbolKind.Function:
                return "qrc:/icon/symbolMethod.svg"
            case LspSymbolKind.Variable:
                return "qrc:/icon/symbolVariable.svg"
            case LspSymbolKind.Constant:
                return "qrc:/icon/symbolConstant.svg"
            case LspSymbolKind.String:
                return "qrc:/icon/symbolString.svg"
            case LspSymbolKind.Number:
                return "qrc:/icon/symbolNumeric.svg"
            case LspSymbolKind.Boolean:
                return "qrc:/icon/symbolBoolean.svg"
            case LspSymbolKind.Array:
                return "qrc:/icon/symbolArray.svg"
            case LspSymbolKind.Object:
                return "qrc:/icon/symbolNamespace.svg"
            case LspSymbolKind.Key:
                return "qrc:/icon/symbolString.svg"
            case LspSymbolKind.Null:
                return "qrc:/icon/prohibited.svg"
            case LspSymbolKind.EnumMember:
                return "qrc:/icon/symbolEnumMember.svg"
            case LspSymbolKind.Struct:
                return "qrc:/icon/symbolStructure.svg"
            case LspSymbolKind.Event:
                return "qrc:/icon/symbolEvent.svg"
            case LspSymbolKind.Operator:
                return "qrc:/icon/symbolOperator.svg"
            case LspSymbolKind.TypeParameter:
                return "qrc:/icon/symbolParameter.svg"
            default:
                console.debug("no symbol icon for", Qt.enumValueToString(LspSymbolKind.Value, kind) || kind)
                return "qrc:/icon/symbolMisc.svg"
        }
    }

    function color(kind: int): string {
        let key
        switch (kind) {
            case LspSymbolKind.File:
                key = "file";
                break
            case LspSymbolKind.Module:
                key = "module";
                break
            case LspSymbolKind.Namespace:
                key = "namespace";
                break
            case LspSymbolKind.Package:
                key = "package";
                break
            case LspSymbolKind.Class:
                key = "class";
                break
            case LspSymbolKind.Method:
                key = "method";
                break
            case LspSymbolKind.Property:
                key = "property";
                break
            case LspSymbolKind.Field:
                key = "field";
                break
            case LspSymbolKind.Constructor:
                key = "constructor";
                break
            case LspSymbolKind.Enum:
                key = "enum";
                break
            case LspSymbolKind.Interface:
                key = "interface";
                break
            case LspSymbolKind.Function:
                key = "function";
                break
            case LspSymbolKind.Variable:
                key = "variable";
                break
            case LspSymbolKind.Constant:
                key = "constant";
                break
            case LspSymbolKind.String:
                key = "string";
                break
            case LspSymbolKind.Number:
                key = "number";
                break
            case LspSymbolKind.Boolean:
                key = "boolean";
                break
            case LspSymbolKind.Array:
                key = "array";
                break
            case LspSymbolKind.Object:
                key = "object";
                break
            case LspSymbolKind.Key:
                key = "key";
                break
            case LspSymbolKind.Null:
                key = "null";
                break
            case LspSymbolKind.EnumMember:
                key = "enumMember";
                break
            case LspSymbolKind.Struct:
                key = "struct";
                break
            case LspSymbolKind.Event:
                key = "event";
                break
            case LspSymbolKind.Operator:
                key = "operator";
                break
            case LspSymbolKind.TypeParameter:
                key = "typeParameter";
                break
            default:
                console.debug("no symbol color for", Qt.enumValueToString(LspSymbolKind.Value, kind) || kind)
                return global.theme.general.fore
        }
        return global.theme.lsp?.structure?.[key]?.fore ?? global.theme.general.fore
    }
}
