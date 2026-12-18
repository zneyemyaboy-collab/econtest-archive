Option Explicit

Dim wordApp, document, inputPath, outputPath

If WScript.Arguments.Count <> 2 Then
    WScript.Echo "usage: export_word_pdf.vbs <input.docx> <output.pdf>"
    WScript.Quit 2
End If

inputPath = WScript.Arguments(0)
outputPath = WScript.Arguments(1)

On Error Resume Next
Set wordApp = CreateObject("Word.Application")
If Err.Number <> 0 Then
    WScript.Echo "CreateObject failed: " & Err.Number & " " & Err.Description
    WScript.Quit 3
End If

wordApp.Visible = False
wordApp.DisplayAlerts = 0
Set document = wordApp.Documents.Open(inputPath, False, True)
If Err.Number <> 0 Then
    WScript.Echo "Open failed: " & Err.Number & " " & Err.Description
    wordApp.Quit
    WScript.Quit 4
End If

document.ExportAsFixedFormat outputPath, 17
If Err.Number <> 0 Then
    WScript.Echo "Export failed: " & Err.Number & " " & Err.Description
    document.Close False
    wordApp.Quit
    WScript.Quit 5
End If

document.Close False
wordApp.Quit
Set document = Nothing
Set wordApp = Nothing
WScript.Echo outputPath
