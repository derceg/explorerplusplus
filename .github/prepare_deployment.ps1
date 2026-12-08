param(
    [Parameter(Mandatory)]
    [string] $ArtifactDirectory,

    [Parameter(Mandatory)]
    [string] $DeploymentDirectory,

    [Parameter(Mandatory)]
    [ValidateSet('dev', 'stable')]
    [string] $DeploymentEnvironment
)

$ErrorActionPreference = "Stop"

$artifactsToDeploy = @(
    'Explorer++.Release.Win32/explorerpp_x86.zip'
    'Explorer++.Release.Win32/explorerpp_translations.zip'
    'Explorer++.Release.Win32/explorerpp_x86_symbols.zip'

    'Explorer++.Release.x64/explorerpp_x64.zip'
    'Explorer++.Release.x64/explorerpp_x64_symbols.zip'

    'Explorer++.Release.ARM64/explorerpp_arm64.zip'
    'Explorer++.Release.ARM64/explorerpp_arm64_symbols.zip'
)

# The installer is still considered pre-release.
if ($DeploymentEnvironment -eq 'dev') {
    $artifactsToDeploy += @(
        'Explorer++.Release.Win32/explorerpp_x86_setup.msi'
        'Explorer++.Release.x64/explorerpp_x64_setup.msi'
    )
}

$artifactsToDeploy = $artifactsToDeploy | ForEach-Object {
    Join-Path $ArtifactDirectory $_
}

# It's necessary for each artifact listed above to exist for a deployment to take place. If any of the artifacts are
# missing, the deployment as a whole is invalid.
foreach ($artifact in $artifactsToDeploy) {
    if (!(Test-Path -LiteralPath $artifact -PathType Leaf)) {
        throw "Required deployment artifact not found: $artifact"
    }
}

New-Item -ItemType Directory -Path $DeploymentDirectory | Out-Null
Copy-Item -LiteralPath $artifactsToDeploy -Destination $DeploymentDirectory