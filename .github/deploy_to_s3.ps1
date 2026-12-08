param(
    [Parameter(Mandatory)]
    [string] $DeploymentDirectory,

    [Parameter(Mandatory)]
    [string] $BucketPathPrefix,

    [Parameter(Mandatory)]
    [string] $BuildNumber,

    [Parameter(Mandatory)]
    [ValidateSet('dev', 'stable')]
    [string] $DeploymentEnvironment
)

$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $true

function Get-DeploymentVersion {
    param(
        [Parameter(Mandatory)]
        [string] $BuildNumber,

        [Parameter(Mandatory)]
        [string] $DeploymentEnvironment
    )

    [xml] $versionProps = Get-Content -LiteralPath 'Explorer++/VersionNumber.props' -Raw

    $propertyGroup = $versionProps.Project.PropertyGroup |
        Where-Object { $_.ExplorerPlusPlusMajorVersion } |
        Select-Object -First 1

    if ($null -eq $propertyGroup) {
        throw "Version properties weren't found in VersionNumber.props"
    }

    $components = @(
        $propertyGroup.ExplorerPlusPlusMajorVersion
        $propertyGroup.ExplorerPlusPlusMinorVersion
        $propertyGroup.ExplorerPlusPlusMicroVersion
    )

    if ($DeploymentEnvironment -eq 'dev') {
        $components += $BuildNumber
    }

    if ($components | Where-Object { $_ -notmatch '^\d+$' }) {
        throw 'All version components must be unsigned integers'
    }

    return $components -join '.'
}

function Copy-ToS3 {
    param(
        [Parameter(Mandatory)]
        [string] $Source,

        [Parameter(Mandatory)]
        [string] $DestinationPrefix,

        [switch] $AllowOverwrite
    )

    $additionalArguments = @()

    if (!$AllowOverwrite) {
        $additionalArguments += '--no-overwrite'
    }

    & aws s3 cp $Source "s3://explorerplusplus-builds/$DestinationPrefix/" @additionalArguments
}

if ($BuildNumber -eq 0) {
    # Only official builds are deployed and all official builds should be assigned non-0 build numbers.
    throw "Invalid build number"
}

$deploymentVersion = Get-DeploymentVersion -BuildNumber $BuildNumber -DeploymentEnvironment $DeploymentEnvironment

foreach ($artifact in Get-ChildItem -LiteralPath $DeploymentDirectory -File) {
    Copy-ToS3 -Source $artifact.FullName -DestinationPrefix "$BucketPathPrefix/$deploymentVersion"
}

$latestVersionPath = Join-Path $DeploymentDirectory 'latest_version.txt'
$deploymentVersion | Out-File -NoNewline $latestVersionPath
Copy-ToS3 -Source $latestVersionPath -DestinationPrefix $BucketPathPrefix -AllowOverwrite