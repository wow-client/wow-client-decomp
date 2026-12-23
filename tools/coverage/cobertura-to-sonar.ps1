param(
    [Parameter(Mandatory = $true)][string]$InputPath,
    [Parameter(Mandatory = $true)][string]$OutputPath
)

# Converte um relatorio de cobertura Cobertura (OpenCppCoverage) no formato
# generico aceito por sonar.coverageReportPaths.
# https://docs.sonarsource.com/sonarqube/latest/analyzing-source-code/test-coverage/generic-test-coverage/

$ErrorActionPreference = 'Stop'

if (-not (Test-Path $InputPath)) {
    throw "Relatorio de entrada nao encontrado: $InputPath"
}

[xml]$document = Get-Content -Path $InputPath -Raw

# path -> linha -> coberta
$files = @{}

foreach ($classNode in $document.SelectNodes('//class')) {
    $fileName = $classNode.GetAttribute('filename')

    if (-not $fileName) {
        continue
    }

    $fileName = $fileName.Replace('\', '/')

    # Cobertura pode trazer caminho absoluto; o Sonar espera caminho relativo
    # a raiz do projeto, entao recorta a partir de "client/".
    $clientIndex = $fileName.ToLowerInvariant().IndexOf('/client/')

    if ($clientIndex -ge 0) {
        $fileName = $fileName.Substring($clientIndex + 1)
    }

    if (-not $files.ContainsKey($fileName)) {
        $files[$fileName] = @{}
    }

    foreach ($lineNode in $classNode.SelectNodes('lines/line')) {
        $number = [int]$lineNode.GetAttribute('number')
        $hits = [int]$lineNode.GetAttribute('hits')

        if ($number -le 0) {
            continue
        }

        $covered = $hits -gt 0

        # Uma linha pode aparecer em varias classes; mantem se qualquer uma cobriu.
        if (-not $files[$fileName].ContainsKey($number) -or $covered) {
            $files[$fileName][$number] = $covered
        }
    }
}

$settings = New-Object System.Xml.XmlWriterSettings
$settings.Indent = $true
$settings.Encoding = New-Object System.Text.UTF8Encoding($false)

$writer = [System.Xml.XmlWriter]::Create($OutputPath, $settings)

try {
    $writer.WriteStartDocument()
    $writer.WriteStartElement('coverage')
    $writer.WriteAttributeString('version', '1')

    foreach ($fileName in ($files.Keys | Sort-Object)) {
        $writer.WriteStartElement('file')
        $writer.WriteAttributeString('path', $fileName)

        foreach ($number in ($files[$fileName].Keys | Sort-Object)) {
            $writer.WriteStartElement('lineToCover')
            $writer.WriteAttributeString('lineNumber', "$number")
            $writer.WriteAttributeString('covered', $(if ($files[$fileName][$number]) { 'true' } else { 'false' }))
            $writer.WriteEndElement()
        }

        $writer.WriteEndElement()
    }

    $writer.WriteEndElement()
    $writer.WriteEndDocument()
} finally {
    $writer.Close()
}

Write-Host "Cobertura convertida: $InputPath -> $OutputPath ($($files.Count) arquivos)"
