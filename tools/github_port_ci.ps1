param([string]$Message='Update desktop port build',[string[]]$Files=@(),[switch]$Status,[string]$RunId,[string]$JobId,[string]$Download,[string]$ArtifactId)
$ErrorActionPreference='Stop'
$env:GIT_TERMINAL_PROMPT='0';$env:GCM_INTERACTIVE='never'
$lines="protocol=https`nhost=github.com`n`n" | git -c credential.interactive=never credential fill
$token=($lines | Where-Object {$_ -like 'password=*'} | Select-Object -First 1).Substring(9)
if(!$token){throw 'No GitHub credential available'}
$headers=@{Authorization="Bearer $token";'User-Agent'='SHIN-desktop-port';Accept='application/vnd.github+json'}
$api='https://api.github.com/repos/lilmik/shin-rebuild'
function Call-GitHub([string]$Path,[string]$Method='GET',$Body=$null){$args=@{Uri="$api/$Path";Headers=$headers;Method=$Method;TimeoutSec=40};if($null-ne $Body){$args.Body=($Body | ConvertTo-Json -Depth 12 -Compress);$args.ContentType='application/json'};Invoke-RestMethod @args}
if($Status){$j=Call-GitHub 'actions/runs?branch=port%2Flinux-macos-universal&per_page=3';$j.workflow_runs | Select-Object id,status,conclusion,html_url,head_sha | ConvertTo-Json;exit}
if($ArtifactId -and $Download){Invoke-WebRequest -Uri "$api/actions/artifacts/$ArtifactId/zip" -Headers $headers -OutFile $Download -TimeoutSec 120;exit}
if($JobId -and $Download){Invoke-WebRequest -Uri "$api/actions/jobs/$JobId/logs" -Headers $headers -OutFile $Download -TimeoutSec 40;exit}
if($RunId -and $Download){Invoke-WebRequest -Uri "$api/actions/runs/$RunId/logs" -Headers $headers -OutFile $Download -TimeoutSec 40;exit}
if(!$Files.Count){throw 'No files specified'}
$ref=Call-GitHub 'git/ref/heads/port/linux-macos-universal';$parent=$ref.object.sha;$commit=Call-GitHub "git/commits/$parent";$entries=@()
$source=(Resolve-Path (Join-Path $PSScriptRoot '..')).Path
foreach($file in $Files){$bytes=[System.IO.File]::ReadAllBytes((Join-Path $source $file));if([System.IO.Path]::GetExtension($file) -eq '.sh'){$text=[System.Text.Encoding]::UTF8.GetString($bytes).Replace("`r`n","`n").Replace("`r","`n");$bytes=[System.Text.Encoding]::UTF8.GetBytes($text)};$blob=Call-GitHub 'git/blobs' 'POST' @{content=[Convert]::ToBase64String($bytes);encoding='base64'};$entries+=@{path=$file.Replace('\','/');mode='100644';type='blob';sha=$blob.sha}}
$tree=Call-GitHub 'git/trees' 'POST' @{base_tree=$commit.tree.sha;tree=$entries}
$new=Call-GitHub 'git/commits' 'POST' @{message=$Message;tree=$tree.sha;parents=@($parent)}
$result=Call-GitHub 'git/refs/heads/port/linux-macos-universal' 'PATCH' @{sha=$new.sha;force=$false}
Write-Output "Published commit $($result.object.sha)"
