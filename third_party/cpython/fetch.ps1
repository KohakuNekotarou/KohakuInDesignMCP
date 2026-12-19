<#
Fetches the CPython that Kohaku MCP for Adobe InDesign carries: python.org's "Windows embeddable package (64-bit)", unchanged.

  fetch.ps1                      download it (once), check its size and SHA-256, unpack it to .\embed
  fetch.ps1 -Deploy <folder>     the same, then mirror .\embed to <folder>\KohakuMCPforInDesign-python (<folder> = where the .pln is)
  fetch.ps1 -Zip <file>          take this file instead of downloading (it has to be the very same package)

To move to another CPython, change $Version, $Size and $Sha256 below - nothing else (README.md says where the two numbers are).
Nothing in the package is edited or removed, and the Python installed on this PC is never used.

Exit code 0: .\embed (and the deployed folder) hold the package. 1: refused - the reason is the last line written.
Keep this file pure ASCII (Windows PowerShell reads a script without a BOM in the ANSI code page).
#>
param(
	[string]$Deploy = "",
	[string]$Zip = ""
)

$ErrorActionPreference = "Stop"
$ProgressPreference = "SilentlyContinue"

$Version = "3.14.10"
$Size = 12619664
$Sha256 = "90905e64a840557d8c1bc4f5b74db3d7ee85e3ffb217611cac1c7813acea4159"

$Name = "python-$Version-embed-amd64.zip"
$Url = "https://www.python.org/ftp/python/$Version/$Name"
$FolderName = "KohakuMCPforInDesign-python"
$Here = Split-Path -Parent $MyInvocation.MyCommand.Path
$Embed = Join-Path $Here "embed"

function Refuse([string]$why)
{
	Write-Output ("REFUSED: " + $why)
	exit 1
}

# What is wrong with the file as the package, or "" when it is the package.
function WrongWith([string]$file)
{
	if (-not (Test-Path -LiteralPath $file -PathType Leaf)) { return "there is no file $file" }
	$length = (Get-Item -LiteralPath $file).Length
	if ($length -ne $Size) { return "$file is $length bytes, the package is $Size" }
	$hash = (Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash.ToLowerInvariant()
	if ($hash -ne $Sha256) { return "the SHA-256 of $file is $hash, the package's is $Sha256" }
	return ""
}

# The package's files: path inside the zip -> length.
function Entries([string]$file)
{
	Add-Type -AssemblyName System.IO.Compression.FileSystem
	$entries = @{}
	$archive = [System.IO.Compression.ZipFile]::OpenRead($file)
	try
	{
		foreach ($entry in $archive.Entries)
		{
			if (-not $entry.FullName.EndsWith("/")) { $entries[$entry.FullName.Replace("/", "\")] = $entry.Length }
		}
	}
	finally { $archive.Dispose() }
	return $entries
}

# True when the folder holds exactly the package's files, each of its length.
function Holds([string]$folder, $entries)
{
	if (-not (Test-Path -LiteralPath $folder -PathType Container)) { return $false }
	$root = (Resolve-Path -LiteralPath $folder).Path.TrimEnd("\")
	$found = @(Get-ChildItem -LiteralPath $root -Recurse -File -Force)
	if ($found.Count -ne $entries.Count) { return $false }
	foreach ($item in $found)
	{
		$relative = $item.FullName.Substring($root.Length + 1)
		if (-not $entries.ContainsKey($relative)) { return $false }
		if ($entries[$relative] -ne $item.Length) { return $false }
	}
	return $true
}

# 1. The zip: the one given, the one downloaded before, or a download now.
if ($Zip -ne "")
{
	$source = $Zip
	$wrong = WrongWith $source
	if ($wrong -ne "") { Refuse $wrong }
}
else
{
	$download = Join-Path $Here "download"
	$source = Join-Path $download $Name
	if ((WrongWith $source) -ne "")
	{
		if (-not (Test-Path -LiteralPath $download)) { New-Item -ItemType Directory -Path $download | Out-Null }
		$partial = $source + ".partial"
		[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12
		try { Invoke-WebRequest -Uri $Url -OutFile $partial -UseBasicParsing -UserAgent "Mozilla/5.0" }
		catch { Refuse ("the download of $Url failed: " + $_.Exception.Message) }
		$wrong = WrongWith $partial
		if ($wrong -ne "")
		{
			Remove-Item -LiteralPath $partial -Force
			Refuse ("what $Url gave is not the package: " + $wrong)
		}
		Move-Item -LiteralPath $partial -Destination $source -Force
		Write-Output "downloaded: $Url"
	}
}

# 2. .\embed: left alone when it already holds the package, made again otherwise.
$entries = Entries $source
if (Holds $Embed $entries)
{
	Write-Output ("embed: unchanged (CPython $Version, " + $entries.Count + " files)")
}
else
{
	if (Test-Path -LiteralPath $Embed) { Remove-Item -LiteralPath $Embed -Recurse -Force }
	Expand-Archive -LiteralPath $source -DestinationPath $Embed
	if (-not (Holds $Embed $entries)) { Refuse "unpacking $source did not give the package's files in $Embed" }
	Write-Output ("embed: unpacked (CPython $Version, " + $entries.Count + " files)")
}

# 3. The folder InDesign's side reads: a mirror of .\embed.
if ($Deploy -ne "")
{
	if (-not (Test-Path -LiteralPath $Deploy -PathType Container)) { Refuse "there is no folder $Deploy to deploy into" }
	$target = Join-Path (Resolve-Path -LiteralPath $Deploy).Path $FolderName
	& robocopy $Embed $target /MIR /NJH /NJS /NFL /NDL /NP /R:1 /W:1 | Out-Null
	$code = $LASTEXITCODE
	if ($code -ge 8) { Refuse "robocopy could not mirror $Embed to $target (exit code $code) - is InDesign holding the files?" }
	if (-not (Holds $target $entries)) { Refuse "$target does not hold the package's files after the mirror" }
	if ($code -eq 0) { Write-Output "deployed: unchanged ($target)" } else { Write-Output "deployed: mirrored ($target)" }
}
exit 0
