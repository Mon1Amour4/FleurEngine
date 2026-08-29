$ErrorActionPreference = 'Stop'

$shaderDir = Join-Path $PSScriptRoot '..\..\Sandbox\Resources\Shaders'
$glslang = 'C:\VulkanSDK\1.4.335.0\Bin\glslangValidator.exe'
$spirvVal = 'C:\VulkanSDK\1.4.335.0\Bin\spirv-val.exe'
$vertexOutput = Join-Path $env:TEMP 'deferredLightingVertex.test.spv'
$fragmentOutput = Join-Path $env:TEMP 'deferredLightingFragment.test.spv'

foreach ($tool in @($glslang, $spirvVal))
{
    if (-not (Test-Path -LiteralPath $tool))
    {
        throw "Missing shader tool: $tool"
    }
}

& $glslang -V -S vert -o $vertexOutput (Join-Path $shaderDir 'deferredLightingVertex.vert')
if ($LASTEXITCODE -ne 0)
{
    throw 'deferredLightingVertex.vert did not compile'
}

& $glslang -V -S frag -o $fragmentOutput (Join-Path $shaderDir 'deferredLightingFragment.frag')
if ($LASTEXITCODE -ne 0)
{
    throw 'deferredLightingFragment.frag did not compile'
}

& $spirvVal $vertexOutput
if ($LASTEXITCODE -ne 0)
{
    throw 'deferredLightingVertex SPIR-V did not validate'
}

& $spirvVal $fragmentOutput
if ($LASTEXITCODE -ne 0)
{
    throw 'deferredLightingFragment SPIR-V did not validate'
}
