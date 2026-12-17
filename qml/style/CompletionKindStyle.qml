pragma Singleton

import QtQml

import UniComm

QtObject {
    function icon(kind: int): string {
        switch (kind) {
            case LspCompletionKind.Text:
                return "qrc:/icon/symbolString.svg"
            case LspCompletionKind.Method:
            case LspCompletionKind.Function:
            case LspCompletionKind.Constructor:
                return "qrc:/icon/symbolMethod.svg"
            case LspCompletionKind.Field:
                return "qrc:/icon/symbolField.svg"
            case LspCompletionKind.Variable:
                return "qrc:/icon/symbolVariable.svg"
            case LspCompletionKind.Class:
                return "qrc:/icon/symbolClass.svg"
            case LspCompletionKind.Interface:
                return "qrc:/icon/symbolInterface.svg"
            case LspCompletionKind.Module:
                return "qrc:/icon/symbolPackage.svg"
            case LspCompletionKind.Property:
                return "qrc:/icon/symbolField.svg"
            case LspCompletionKind.Unit:
                return "qrc:/icon/symbolRuler.svg"
            case LspCompletionKind.Value:
                return "qrc:/icon/symbolConstant.svg"
            case LspCompletionKind.Enum:
                return "qrc:/icon/symbolEnum.svg"
            case LspCompletionKind.Keyword:
                return "qrc:/icon/symbolKeyword.svg"
            case LspCompletionKind.Snippet:
                return "qrc:/icon/symbolSnippet.svg"
            case LspCompletionKind.Color:
                return "qrc:/icon/color.svg"
            case LspCompletionKind.File:
                return "qrc:/icon/symbolFile.svg"
            case LspCompletionKind.Reference:
                return "qrc:/icon/link.svg"
            case LspCompletionKind.Folder:
                return "qrc:/icon/folder.svg"
            case LspCompletionKind.EnumMember:
                return "qrc:/icon/symbolEnumMember.svg"
            case LspCompletionKind.Constant:
                return "qrc:/icon/symbolConstant.svg"
            case LspCompletionKind.Struct:
                return "qrc:/icon/symbolStructure.svg"
            case LspCompletionKind.Event:
                return "qrc:/icon/symbolEvent.svg"
            case LspCompletionKind.Operator:
                return "qrc:/icon/symbolOperator.svg"
            case LspCompletionKind.TypeParameter:
                return "qrc:/icon/symbolParameter.svg"
            default:
                console.debug("no completion icon for", Qt.enumValueToString(LspCompletionKind.Kind, kind) || kind)
                return "qrc:/icon/symbolMisc.svg"
        }
    }

    function color(kind: int): string {
        const colors = global.theme.lsp.completion
        switch (kind) {
            case LspCompletionKind.Text:
                return colors.text.fore
            case LspCompletionKind.Method:
                return colors.method.fore
            case LspCompletionKind.Function:
                return colors.function.fore
            case LspCompletionKind.Constructor:
                return colors.constructor.fore
            case LspCompletionKind.Field:
                return colors.field.fore
            case LspCompletionKind.Variable:
                return colors.variable.fore
            case LspCompletionKind.Class:
                return colors.class.fore
            case LspCompletionKind.Interface:
                return colors.interface.fore
            case LspCompletionKind.Module:
                return colors.module.fore
            case LspCompletionKind.Property:
                return colors.property.fore
            case LspCompletionKind.Unit:
                return colors.unit.fore
            case LspCompletionKind.Value:
                return colors.value.fore
            case LspCompletionKind.Enum:
                return colors.enum.fore
            case LspCompletionKind.Keyword:
                return colors.keyword.fore
            case LspCompletionKind.Snippet:
                return colors.snippet.fore
            case LspCompletionKind.Color:
                return colors.color.fore
            case LspCompletionKind.File:
                return colors.file.fore
            case LspCompletionKind.Reference:
                return colors.reference.fore
            case LspCompletionKind.Folder:
                return colors.folder.fore
            case LspCompletionKind.EnumMember:
                return colors.enumMember.fore
            case LspCompletionKind.Constant:
                return colors.constant.fore
            case LspCompletionKind.Struct:
                return colors.struct.fore
            case LspCompletionKind.Event:
                return colors.event.fore
            case LspCompletionKind.Operator:
                return colors.operator.fore
            case LspCompletionKind.TypeParameter:
                return colors.typeParameter.fore
            default:
                console.debug("no completion color for", Qt.enumValueToString(LspCompletionKind.Kind, kind) || kind)
                return global.theme.general.fore
        }
    }
}
