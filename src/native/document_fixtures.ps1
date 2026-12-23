param([Parameter(Mandatory)][string]$Directory)
$ErrorActionPreference = 'Stop'
if ([IO.Directory]::Exists($Directory) -or [IO.File]::Exists($Directory)) { throw 'Fixture directory must be new.' }
[IO.Directory]::CreateDirectory($Directory) | Out-Null
Add-Type -AssemblyName System.IO.Compression.FileSystem
Add-Type -AssemblyName System.IO.Compression
function Write-Package([string]$name, [hashtable]$entries) {
    $zip = [IO.Compression.ZipFile]::Open((Join-Path $Directory $name), [IO.Compression.ZipArchiveMode]::Create)
    try {
        foreach ($entry in $entries.GetEnumerator()) {
            $stream = $zip.CreateEntry($entry.Key).Open()
            $writer = [IO.StreamWriter]::new($stream, [Text.UTF8Encoding]::new($false))
            try { $writer.Write($entry.Value) } finally { $writer.Dispose(); $stream.Dispose() }
        }
    } finally { $zip.Dispose() }
}
$types = '<?xml version="1.0" encoding="UTF-8"?><Types xmlns="http://schemas.openxmlformats.org/package/2006/content-types"><Default Extension="rels" ContentType="application/vnd.openxmlformats-package.relationships+xml"/><Default Extension="xml" ContentType="application/xml"/>'
$rels = '<?xml version="1.0" encoding="UTF-8"?><Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships"><Relationship Id="rId1" Type="http://schemas.openxmlformats.org/officeDocument/2006/relationships/officeDocument" Target="'
Write-Package 'sample.docx' @{
    '[Content_Types].xml' = $types + '<Override PartName="/word/document.xml" ContentType="application/vnd.openxmlformats-officedocument.wordprocessingml.document.main+xml"/></Types>'
    '_rels/.rels' = $rels + 'word/document.xml"/></Relationships>'
    'word/document.xml' = '<?xml version="1.0"?><w:document xmlns:w="http://schemas.openxmlformats.org/wordprocessingml/2006/main"><w:body><w:p><w:r><w:t>Document fixture alpha</w:t></w:r></w:p></w:body></w:document>'
}
Write-Package 'sample.xlsx' @{
    '[Content_Types].xml' = $types + '<Override PartName="/xl/worksheets/sheet1.xml" ContentType="application/vnd.openxmlformats-officedocument.spreadsheetml.worksheet+xml"/></Types>'
    '_rels/.rels' = $rels + 'xl/worksheets/sheet1.xml"/></Relationships>'
    'xl/worksheets/sheet1.xml' = '<?xml version="1.0"?><worksheet xmlns="http://schemas.openxmlformats.org/spreadsheetml/2006/main"><sheetData><row><c t="inlineStr"><is><t>Document fixture alpha</t></is></c></row></sheetData></worksheet>'
}
Write-Package 'sample.pptx' @{
    '[Content_Types].xml' = $types + '<Override PartName="/ppt/slides/slide1.xml" ContentType="application/vnd.openxmlformats-officedocument.presentationml.slide+xml"/></Types>'
    '_rels/.rels' = $rels + 'ppt/slides/slide1.xml"/></Relationships>'
    'ppt/slides/slide1.xml' = '<?xml version="1.0"?><p:sld xmlns:p="http://schemas.openxmlformats.org/presentationml/2006/main" xmlns:a="http://schemas.openxmlformats.org/drawingml/2006/main"><p:cSld><a:p><a:r><a:t>Document fixture alpha</a:t></a:r></a:p></p:cSld></p:sld>'
}
$stream = "BT /F1 18 Tf 50 750 Td (Document fixture alpha) Tj ET"
$objects = @('<< /Type /Catalog /Pages 2 0 R >>','<< /Type /Pages /Kids [3 0 R] /Count 1 >>',
    '<< /Type /Page /Parent 2 0 R /MediaBox [0 0 612 792] /Resources << /Font << /F1 4 0 R >> >> /Contents 5 0 R >>',
    '<< /Type /Font /Subtype /Type1 /BaseFont /Helvetica >>',"<< /Length $($stream.Length) >>`nstream`n$stream`nendstream")
$pdf = "%PDF-1.4`n"; $offsets = @(0)
for ($i = 0; $i -lt $objects.Count; $i++) {
    $offsets += $pdf.Length; $pdf += "$($i+1) 0 obj`n$($objects[$i])`nendobj`n"
}
$xref = $pdf.Length; $pdf += "xref`n0 6`n0000000000 65535 f `n"
foreach ($offset in $offsets[1..5]) { $pdf += ('{0:0000000000} 00000 n ' -f $offset) + "`n" }
$pdf += "trailer`n<< /Size 6 /Root 1 0 R >>`nstartxref`n$xref`n%%EOF`n"
[IO.File]::WriteAllText((Join-Path $Directory 'sample.pdf'), $pdf, [Text.Encoding]::ASCII)
