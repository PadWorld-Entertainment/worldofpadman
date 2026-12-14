# Vulkan-Renderer: Feature-Parität mit OpenGL2 (`renderergl2`)

Diese Analyse dokumentiert alle fehlenden Features, GL2-exklusiven Shader-/Material-Eigenschaften, Cvars, Vulkan-Architekturänderungen und WoP-UI-Anpassungen, um `code/renderer_vulkan/` (Quake3e-`renderervk`-Basis) auf das visuelle und funktionale Niveau von `code/renderergl2/` in World of Padman zu heben.

---

## 1. Ist-Stand: Was `renderer_vulkan` bereits bietet vs. was fehlt

### Bereits vorhanden (Quake3e-`renderervk`-Basis + WoP-Anpassungen)
- FBO-Rendering (`r_fbo`), MSAA (`r_ext_multisample`), Supersampling (`r_ext_supersample`), Render-Scaling (`r_renderScale`).
- Post-Processing-Grundgerüst: Bloom (`r_bloom*`), Gamma (`r_gamma`), Greyscale (`r_greyscale`), Ordered Dithering (`r_dither`).
- Per-Pixel-Dynamic-Lights (`USE_PMLIGHT`, `r_dlightMode` 0/1/2 – jedoch ohne Material-Normal/Specular-BRDF und ohne Schatten).
- Statische Welt-VBOs (`vk_vbo.c`, `r_vbo`), Licht-Flares (`vk_flares.c`), klassische Schatten (`cg_shadows` 1 = Blob, 2 = Stencil, 3 = Planar).
- WoP-spezifische Integration: `R_ParseShaderSun` / `r_mapSunDirection` (Sky-Lens-Flares), 16-Frame-`animMap`, PNG/JPG/TGA-Screenshots (`r_screenshotFormat`), WoP-Levelshots (`MAX_LEVELSHOTS`), `r_noborder`, `displayAspect`, HiDPI (`SDL_Vulkan_GetDrawableSize`).
- Build-Zeit-SPIR-V-Kompilierung über `shaders.cmake` (`glslangValidator`).

### Zentrale strukturelle Lücken gegenüber `renderergl2`
1. **Kein `.mtr`-Material-System & keine GL2-Shader-Properties** (u. a. nutzt WoP bereits `wop/scripts.pk3dir/scripts/pad_skyboxes.mtr` und `wop/padpack.pk3dir/scripts/wop_padpack-skyboxes.mtr` mit `q3gl2_sun`).
2. **Kein Material-/PBR-/Normal-/Parallax-/Specular-/Deluxe-/Cubemap-Shading** (`lightall`-Pipeline fehlt; Vertex-Format kennt keine Tangenten oder Light-Direction).
3. **Keine Shadow Maps** (weder 4-Kaskaden-Sonnenschatten noch Projected Entity Shadows, noch Depth-Prepass).
4. **Kein echtes Floating-Point-HDR**: `r_hdr 1` nutzt aktuell `VK_FORMAT_R16G16B16A16_UNORM` (klemmt bei `1.0`) statt `VK_FORMAT_R16G16B16A16_SFLOAT`; Tone Mapping, Auto-Exposure, SSAO und Dynamic Sun Rays fehlen.
5. **Keine DDS-/BC-Texturkompression**, kein Textur-Upsampling, keine prozeduralen Normalmaps, kein Anaglyph-3D.
6. **WoP-UI sperrt den „Effects“-Tab** und Teile des Video-Menüs hart auf `cl_renderer == "opengl2"`.

---

## 2. GL2-exklusive Shader- & Material-Features (`tr_shader.c`)

### 2.1 `.mtr`-Dateien (Material-Overrides)
- **GL2-Verhalten** (`code/renderergl2/tr_shader.c`, `ScanAndLoadShaderFiles`): Für jede gefundene `scripts/*.shader` prüft GL2 zuerst, ob eine namensgleiche `scripts/*.mtr` existiert, und lädt diese statt der `.shader`.
- **Relevanz in WoP**:
  - `wop/scripts.pk3dir/scripts/pad_skyboxes.mtr` (20+ Skybox-Definitionen mit `q3gl2_sun`)
  - `wop/padpack.pk3dir/scripts/wop_padpack-skyboxes.mtr`
- **Änderung in Vulkan**: `.mtr`-Auflösung vor `.shader` in `code/renderer_vulkan/tr_shader.c` implementieren.

### 2.2 Shader-Level-Keywords (GL2-only)
| Keyword | Syntax | Bedeutung / benötigte Umsetzung |
|---|---|---|
| `q3gl2_sun` | `q3gl2_sun <r> <g> <b> <intensity> <degrees> <elevation> [<mapLightScale>] <shadowScale>` | `R_ParseShaderSun()` liest bereits Richtung, Farbe und `shadowScale`, aber Vulkan nutzt `sun.type == SHADER_SUN_GL2` und `sun.shadowScale` noch nicht, um `tr.sunShadows = qtrue`, `tr.sunShadowScale`, dynamisches Sonnenlicht und CSM-Schatten zu aktivieren. |
| `q3gl2_tonemap` | `q3gl2_tonemap <toneMapMin> <toneMapAvg> <toneMapMax> <autoExposureMin> <autoExposureMax>` | Setzt pro Map/Sky-Shader `tr.toneMinAvgMaxLevel[3]` und `tr.autoExposureMinMax[2]` für Tone Mapping und Auto-Exposure. |

### 2.3 Stage-Level-Keywords (GL2-only)
| Keyword | Parameter / Varianten | Bedeutung |
|---|---|---|
| `stage` | `diffuseMap`, `normalMap`, `bumpMap`, `normalParallaxMap`, `bumpParallaxMap`, `specularMap` | Kennzeichnet die Rolle einer Stage für den Material-Kollaps (`ST_DIFFUSEMAP`, `ST_NORMALMAP`, `ST_NORMALPARALLAXMAP`, `ST_SPECULARMAP`). `bumpMap`/`bumpParallaxMap` sind Aliase für Normal-/Parallax-Maps. |
| `normalScale` | `<xy>` \| `<x> <y>` \| `<x> <y> <height>` | Skaliert X/Y-Stärke (auch negativ zum Spiegeln) und optional die Parallax-Tiefe (`.a`) der Normalmap (`stage->normalScale`). |
| `parallaxDepth` | `<value>` | Setzt maximale Parallax-Tiefe (`stage->normalScale[3]`, Default `r_baseParallax = 0.05`). |
| `specularReflectance` | `<value>` | Basis-Reflexion bei senkrechtem Einfall (Default `r_baseSpecular = 0.04`); bei `r_pbr 1` als Metallic-Schwelle (`< 0.5 ? 0 : 1`) interpretiert. |
| `specularExponent` | `<value>` | Blinn-Phong-Exponent (0..8190), wird intern in Gloss/Smoothness umgerechnet (`stage->specularScale`). |
| `gloss` | `<value>` | Direkter Gloss-Wert (Umrechnung in Smoothness bei `r_pbr 1`). |
| `roughness` | `<value>` | Rauheit (`1.0 - roughness` bei `r_pbr 1`, sonst Umrechnung in Gloss). |
| `specularScale` | `<rgb> <gloss>` \| `<metallic> <smoothness>` (PBR) \| `<r> <g> <b>` \| `<r> <g> <b> <gloss>` | Skaliert Specular-Farbe/Metallic und Gloss/Smoothness (`stage->specularScale`). |
| `rgbGen vertexLit` | — | Wie `rgbGen vertex`, aber mit Lichtrichtung aus dem Lightgrid für Normal-/Specular-Shading. |
| `rgbGen exactVertexLit` | — | Wie `rgbGen exactVertex`, ebenfalls mit Lightgrid-Lichtrichtung für Normal-/Specular-Shading. |
| `map $deluxemap` | — | Referenziert die Deluxemap des aktuellen BSP-Lightmaps direkt als Stage-Textur. |

### 2.4 Automatische Material-Textur-Erkennung & Stage-Kollaps (`CollapseStagesToGLSL` / `CollapseStagesToLightall`)
- **Automatische Suffix-Suche** (wenn im Shader keine explizite `stage normalMap` / `specularMap` definiert ist, für beleuchtete Diffuse-Stages):
  - `<basename>_nh` → Normalmap + Height im Alpha-Kanal (aktiviert `PARALLAXMAP`, sofern `r_parallaxMapping > 0`).
  - `<basename>_n` → Fallback-Normalmap (ohne Height).
  - `<basename>_s` → Specular-Map (RGB = Specular-Farbe, Alpha = Gloss; bei `r_pbr 1`: R = Smoothness/Gloss, G = Metallic).
- **Stage-Kollaps**:
  - Fasst aufeinanderfolgende Diffuse-, Normal/Parallax-, Specular- und Lightmap-Stages (plus automatisch zugewiesene Deluxemap und Cubemap) zu einer einzigen beleuchteten `lightall`-Stage zusammen (inkl. Swapping falls Lightmap-Stage vor Diffuse-Stage steht).
  - Konvertiert verbleibende reine Lightmap-Stages bei `r_sunlightMode > 0` (mit `tr.whiteImage` als Diffuse) sowie `CGEN_LIGHTING_DIFFUSE`-Stages in `lightall`-Stages, damit dynamische Sonnenschatten konsistent auf die gesamte Szene wirken.

---

## 3. Beleuchtung & Material-Shading (`lightall`-Pipeline)

### 3.1 Normal Mapping
- **Cvars**: `r_normalMapping`, `r_baseNormalX`, `r_baseNormalY`, `r_genNormalMaps`.
- **Tangentenraum**:
  - Berechnung und Speicherung von `vec4_t tangent` (XYZ = Tangente, W = Bitangent-Handedness `±1`) für BSP-Flächen, Bezier-Patches (`tr_curve.c`), MD3 (`tr_model.c`), MDR (`tr_animation.c`), IQM (`tr_model_iqm.c`) und dynamische Tess-Geometrie (`tr_surface.c`).
  - Rekonstruktion von `N.z = sqrt(clamp(0.25 - N.x^2 - N.y^2, 0, 1))` im Fragment-Shader und Transformation über `tangentToWorld = mat3(T, B, N)`.
  - Unterstützung von Normalmap-Channel-Swizzle (`AG` statt `RG`) für komprimierte Normalmaps (BC5/RGTC bzw. DXT5nm).
- **Prozedurale Normalmaps (`r_genNormalMaps`)**: Sobel-Filter beim Texturladen (`tr_image.c`), falls keine `_n`/`_nh`-Textur existiert.

### 3.2 Parallax Mapping
- **Cvars**: `r_parallaxMapping` (`0` = aus, `1` = Parallax Occlusion Mapping, `2` = Relief Mapping mit Binary Search), `r_parallaxMapOffset`, `r_parallaxMapShadows`, `r_baseParallax`.
- **Shader-Logik** (vgl. `code/renderergl2/glsl/lightall_fp.glsl`):
  - `RayIntersectDisplaceMap`: 16 lineare Suchschritte + Interpolation (POM) bzw. 6 binäre Verfeinerungsschritte (Relief).
  - `LightRay`: 16-Schritt-Raymarch in Richtung Lichtvektor für Parallax-Self-Shadowing (`r_parallaxMapShadows`).
  - Bei Vertex-/Bone-animierten Meshes deaktiviert (wie in GL2).

### 3.3 Specular, Gloss & PBR
- **Cvars**: `r_specularMapping`, `r_baseSpecular`, `r_baseGloss`, `r_glossType` (`0` = Gloss, `1` = Smoothness, `2` = Roughness, `3` = Shininess), `r_pbr`, `r_deluxeSpecular`.
- **BRDF & Energieerhaltung**:
  - Diffuse-Anteil (`CalcDiffuse`) und Specular-Anteil (`CalcSpecular` mit Schlick-Fresnel / GGX-Verteilung / Tri-Ace-Gleichungen aus `lightall_fp.glsl`).
  - Energieerhaltung: Non-PBR `diffuse *= (1 - specular.rgb)`; PBR `specular.rgb = mix(0.04, baseColor, metal)`, `diffuse *= (1 - metal)` inkl. Linearisierung (`rgb * rgb` / `sqrt`).
  - Ambient-Recovery (`lightColor *= 0.75`, Division durch `max(surfNL, 0.25)`), damit Normalmaps in flach beleuchteten Bereichen nicht schwarz ausbrennen.

### 3.4 Deluxe Mapping & HDR-Lightmaps
- **Cvars**: `r_deluxeMapping`, `r_floatLightmap`.
- **BSP-Laden (`tr_bsp.c`)**:
  - Erkennung von Deluxemap-BSPs (`tr.worldDeluxeMapping`): gerade Lightmap-Indizes = Lightmap, ungerade = Deluxemap (in getrennte Atlanten `tr.lightmaps[]` und `tr.deluxemaps[]` packen).
  - Wenn ein BSP keine Deluxemaps enthält (oder bei `vertexLit`): Lichtrichtung pro Vertex aus dem BSP-Lightgrid samplen und als Vertex-Attribut `ATTR_LIGHTDIRECTION` übergeben.
  - `r_floatLightmap`: HDR-Lightmap-Support (`VK_FORMAT_R16G16B16A16_SFLOAT` statt 8-Bit-UNORM, kein Überbright-Clipping).

### 3.5 Dynamische Lichter (`r_dlightMode`)
- **Abgleich der Semantik**:
  - WoP-UI (`code/ui/ui_effects.c`) bietet: `0` = Brightening (VQ3), `1` = Lightening (echte Beleuchtung ohne Schatten), `2` = Light & Shadow.
  - Quake3e Vulkan nutzt aktuell `r_dlightMode` als `0` = VQ3, `1` = Per-Pixel Welt, `2` = Per-Pixel Welt + MD3 (reines diffuses Punktlicht ohne Normal-/Specular-Maps und ohne Schatten).
- **Ziel für Parität**:
  - Modus `1`: Per-Pixel-Dlight-Pass nutzt Normalmap, Specularmap, Gloss/PBR-BRDF und Tangentenraum (analog zu GL2 `lightall` mit `USE_LIGHT_VECTOR` für dynamische Lichter) auf Welt- **und** Modell-Geometrie.
  - Modus `2`: Zusätzlich Point-Light-Shadow-Cubemaps (`tr.shadowCubemaps[]`, siehe Abschnitt 4.3).

### 3.6 Cubemaps & Image-Based Lighting (`r_cubeMapping`)
- **Cvars & Commands**: `r_cubeMapping` (`0` = aus, `1` = sphärische Parallax-Korrektur, `2` = Box-Parallax `hitCube`), `r_cubemapSize`, Konsolenbefehl `exportCubemaps`.
- **Umsetzung**:
  - Einlesen von `cubemapProbe`-Entities (bzw. Standard-Probes) aus dem BSP (`R_LoadCubemaps`).
  - Laden vorberechneter `cubemaps/<mapname>/<index>.dds` oder Live-Rendering der 6 Seiten beim Map-Start (`R_RenderAllCubemaps`) inkl. Mipmap-Filterung für Roughness-Lookup (`ROUGHNESS_MIPS * roughness`).
  - Zuweisung der nächsten Cubemap pro DrawSurface (`cubemapIndex`), `EnvironmentBRDF` + Parallax-korrigierter Reflexionsvektor im `lightall`-Shader.

### 3.7 Dynamisches Sonnenlicht (`r_sunlightMode`)
- **Cvars**: `r_sunlightMode` (`0` = Aus, `1` = Dynamic / `SHADOWMAP_MODULATE`, `2` = Hybrid / `USE_PRIMARY_LIGHT`), `r_forceSun` (`0`/`1`/`2`), `r_forceSunLightScale`, `r_forceSunAmbientScale`.
- **Integration im `lightall`-Shader**:
  - Sampling der Screen-Space-Shadow-Maske (`u_ShadowMap`, `gl_FragCoord.xy * fbufScale`) multipliziert mit `clamp(dot(N, sunDir), 0, 1)`.
  - Modus `1`: Moduliert Lightmap (`shadowValue * (1 - ambient) + ambient`) + addiert Sonnen-Specular.
  - Modus `2`: Addiert komplettes Sonnen-Diffuse + -Specular multipliziert mit `shadowValue`.

---

## 4. Schatten-Systeme

### 4.1 Depth Prepass (`r_depthPrepass`)
- **Zweck**: Zwingend erforderlich für `r_sunShadows` (`shadowmask`), `r_ssao`, `r_drawSunRays` und zur Vermeidung von Overdraw bei teuren `lightall`-Shadern.
- **Umsetzung in Vulkan**:
  - Dedizierter Depth-Only-Renderpass vor dem Main-Pass (inkl. Alpha-Test-Varianten für Laub/Gitter).
  - Depth-Image mit `VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT` + separater Depth-Only-`VkImageView` (`VK_IMAGE_ASPECT_DEPTH_BIT`).
  - **Wichtig bei MSAA**: Vulkan erlaubt kein `vkCmdResolveImage` auf Depth-Bilder. Entweder `VK_KHR_depth_stencil_resolve` (Vulkan 1.2 / Extension) oder ein Fullscreen-Depth-Resolve-Shader (`texelFetch` über `sampler2DMS`), um eine single-sampled Depth-Textur (`hdrDepth`) für ShadowMask, SSAO und Depth-Blur zu erzeugen.

### 4.2 Cascaded Shadow Maps (CSM) für Sonnenlicht (`r_sunShadows`)
- **Cvars**: `r_sunShadows`, `r_shadowMapSize` (`512` / `1024` / `2048` / `4096`), `r_shadowFilter` (`0` = Hard, `1` = 3-Tap Rotated PCF, `2` = 9-Tap Rotated PCF), `r_shadowBlur`, `r_shadowCascadeZNear`, `r_shadowCascadeZFar`, `r_shadowCascadeZBias`.
- **Pipeline**:
  1. Berechnung von **4 Frustum-Kaskaden** + Orthoprojektionsmatrizen `sunShadowMvp[0..3]` (Texel-Snapping gegen Shadow-Shimmering, vgl. `tr_main.c`).
  2. 4 Depth-Only-Renderpässe in `sunShadowDepthImage[0..3]` mit `shadowfill`-Shader (inkl. Alpha-Test, Vertex-Animation, Bone-Animation) und Depth-Bias/Depth-Clamp.
  3. **Screen-Space-Shadow-Mask-Pass** (`shadowmask`): Rekonstruiert Weltposition aus `hdrDepth`, wählt Kaskade 0–3, sampelt `sampler2DShadow` (`VkSamplerCreateInfo.compareEnable = VK_TRUE`, `VK_COMPARE_OP_LESS_OR_EQUAL`) mit PCF gemäß `r_shadowFilter`, schreibt nach `screenShadow` (`VK_FORMAT_R8_UNORM`).
  4. **Bilateraler Depth-Blur (`r_shadowBlur`)**: 2-Pass-Separierungs-Blur (horizontal/vertikal, `depthblur`) unter Berücksichtigung von `hdrDepth`, damit Schatten nicht über Geometrie-Kanten bluten.

### 4.3 Projected Entity Shadows (`pshadow`) & Point-Light-Shadows
- **Projected Shadows (`r_pshadowDist`, `MAX_DRAWN_PSHADOWS = 16`)**:
  - Sammeln & Mergen naher schattenwerfender Entities (`R_AddEntitySurfaces` / `tr_main.c`), Rendern in kleine Shadow-Attachments, Projektions-Pass (`pshadow`-Shader) über `QSORT_PSHADOW_SHIFT`-Bit.
- **Point-Light-Shadows (`r_dlightMode 2`)**:
  - Cube-Depth-Maps für aktive dynamische Lichter (`shadowCubemaps[]`), Omni-Directional-Depth-Sampling im Dlight-Pass (in GL2 derzeit nur teilweise/fehlerhaft implementiert, aber im WoP-Effekte-Menü als Option vorhanden – sollte sauber umgesetzt oder konsistent dokumentiert werden).

---

## 5. HDR & Post-Processing-Pipeline (`tr_postprocess.c`)

### 5.1 Echtes Floating-Point-HDR (`r_hdr`)
- **Kritische Änderung in `code/renderer_vulkan/vk.c`**:
  - Aktuell liefert `get_hdr_format()` bei `r_hdr 1` `VK_FORMAT_R16G16B16A16_UNORM` (Wertebereich `[0, 1]`, kein echtes HDR!).
  - Umstellung auf **`VK_FORMAT_R16G16B16A16_SFLOAT`** (mit `vkGetPhysicalDeviceFormatProperties`-Prüfung auf `COLOR_ATTACHMENT_BIT`, `COLOR_ATTACHMENT_BLEND_BIT`, `SAMPLED_IMAGE_FILTER_LINEAR_BIT` und Fallback auf `UNORM` falls nicht unterstützt).
  - Entsprechende HDR-Attachments für MSAA-Resolve, Color-Buffer und Post-Process-Input.

### 5.2 Tone Mapping & Auto-Exposure
- **Cvars**: `r_postProcess`, `r_toneMap`, `r_autoExposure`, `r_cameraExposure`, `r_forceToneMap`, `r_forceToneMapAvg`, `r_forceToneMapMin`, `r_forceToneMapMax`, `r_forceAutoExposure`, `r_forceAutoExposureMin`, `r_forceAutoExposureMax`.
- **Renderpässe**:
  1. `calclevels4x`-Pass: Berechnet Log-Luminanz (`min`, `avg`, `max`) in ein 256×256-`RGBA16F`-Target (alle 5 Frames aktualisiert).
  2. Downscale-Kette (256 → 128 → … → 1×1) nach `targetLevels`.
  3. Zeitliche Glättung (Alpha-Blend `0.03` bzw. `0.1`) in `calcLevels`.
  4. `tonemap`-Pass: Wendet Belichtung (`exp2(r_cameraExposure - autoExposure)`), Tone-Mapping-Kurve (`tonemap_fp.glsl`) und optional `r_gamma` / `r_greyscale` / `r_dither` / `r_bloom` kombiniert vor dem Swapchain-Output an.

### 5.3 Screen-Space Ambient Occlusion (`r_ssao`)
- **Cvar**: `r_ssao`.
- **Renderpässe**:
  1. `ssao`-Pass auf Quarter-Resolution-Target (`quarter[0]`, basierend auf `hdrDepth` + `viewInfo`).
  2. 2-Pass tiefensensitiver Bilateral-Blur (`depthblur`, horizontal nach `quarter[1]`, vertikal nach `screenSsao`).
  3. Multiplikatives Compositing von `screenSsao` auf den Szenen-Buffer (oder direkt im Lighting-Pass).

### 5.4 Dynamic Sun Rays / God Rays (`r_drawSunRays`)
- **Cvar**: `r_drawSunRays`.
- **Umsetzung in Vulkan**:
  - **Vulkan Occlusion Query Pool** (`VkQueryPool`, `VK_QUERY_TYPE_OCCLUSION`, Double-Buffered analog zu `tr.sunFlareQuery[2]`), Auslesen mit `vkGetQueryPoolResults` (`VK_QUERY_RESULT_WAIT_BIT` auf dem Vor-Vor-Frame, ohne Pipeline-Stall).
  - Rendern der Sonnen-Maske gegen den Tiefenpuffer in `sunRays`-FBO.
  - Downsample + Multiplikation mit HDR-Szenenfarbe nach `quarter[0]`.
  - 2× Radial-Blur-Ping-Pong-Passes (`quarter[0]` ↔ `quarter[1]`) um die projizierte Sonnenposition.
  - Additives Blending über den HDR-Color-Buffer vor dem Tone Mapping.

### 5.5 Bokeh Blur & Anaglyph-3D
- **Bokeh Blur** (`bokeh_fp.glsl` / `RB_BokehBlur`): Optionaler Post-Process-Blur (Quarter/16th-Res + `bokeh`-Kernel).
- **Anaglyph-3D (`r_anaglyphMode` 0..8, `r_stereoEnabled`)**:
  - Im WoP-Display-Menü (`code/ui/ui_display.c`) direkt konfigurierbar, in `renderer_vulkan/tr_init.c` derzeit auskommentiert.
  - Umsetzung über Color-Write-Mask-Bits in der Pipeline-Definition (`VkPipelineColorBlendAttachmentState.colorWriteMask`) analog zu GL2 `RC_COLORMASK` (Anmerkung: `RC_COLORMASK` existiert bereits in `renderer_vulkan/tr_backend.c`, muss aber an die Vulkan-Pipeline-ColorWriteMask angebunden werden).

---

## 6. Texturen, Geometrie, VBOs & Debugging

### 6.1 DDS & GPU-Texturkompression
- **Cvar**: `r_ext_compressed_textures` (`0` = aus, `1` = DXT/BC1/BC3 + RGTC/BC4/BC5, `2` = BPTC/BC7).
- **Änderungen**:
  - `code/renderergl2/tr_image_dds.c` nach `code/renderercommon/` verschieben oder in `renderer_vulkan` einbinden (Laden + Exportieren von `.dds`, u. a. für Cubemaps).
  - Mapping komprimierter Formate in `vk.c` (`VK_FORMAT_BC1_RGBA_UNORM_BLOCK`, `VK_FORMAT_BC3_UNORM_BLOCK`, `VK_FORMAT_BC4_UNORM_BLOCK`, `VK_FORMAT_BC5_UNORM_BLOCK`, `VK_FORMAT_BC7_UNORM_BLOCK`) mit Prüfung von `device_features.textureCompressionBC`.
  - `glConfig.textureCompression` entsprechend setzen (aktuell fest `TC_NONE`).

### 6.2 Image Upsampling & Normalmap-Generierung
- **Cvars**: `r_imageUpsample`, `r_imageUpsampleMaxSize`, `r_imageUpsampleType` (FCBI-Interpolation), `r_genNormalMaps`.
- Übernahme der CPU-Bildverarbeitungsfunktionen (`R_ResampleTexture` / FCBI / Sobel-Normalmap-Generator) aus `code/renderergl2/tr_image.c` in `tr_image.c` (oder gemeinsame Auslagerung nach `renderercommon`).

### 6.3 Vertex-Layout, GPU-Animation & Debugging
- **Vertex-Attribute**:
  - Erweiterung der dynamischen Tess- und statischen VBO-Buffers (`vk_vbo.c`, `vk.c`) um `tangent` (`vec4`), `lightDir` (`vec3`, für `vertexLit` / Deluxemap-Fallback).
  - Optional (für hohe Performance bei vielen Modellen + Schatten-Passes): GPU-seitige MD3-Vertex-Interpolation (`pos2`, `norm2`, `tan2`, `u_VertexLerp`), GPU-IQM/MDR-Bone-Skinning (`boneIndexes`, `boneWeights`, `u_BoneMatrix[]`) und GPU-Vertex-Deforms (`WAVE`, `BULGE`, `MOVE`, `AUTOSPRITE`), analog zu `lightall_vp.glsl` / `generic_vp.glsl` / `shadowfill_vp.glsl`.
- **Weitere GL2-Cvars**:
  - `r_measureOverdraw`: Stencil-Inkrement-Modus + Debug-Overlay zur Overdraw-Analyse.
  - `r_ignoreDstAlpha`: Blend-Override für `GL_DST_ALPHA` / `GL_ONE_MINUS_DST_ALPHA`.
  - `r_ext_framebuffer_multisample`: Alias/Synchronisation mit `r_ext_multisample` (wird von `code/ui/ui_video.c` geschrieben).

---

## 7. Notwendige Architektur-Änderungen im Vulkan-Backend (`vk.c` / `vk.h` / `shaders.cmake`)

### 7.1 Descriptor-Set-Layouts & Uniform-Architektur
- **Aktuell**: Max. 3 Textur-Sets (`ST0..ST2`) + 1 Uniform-Buffer + 1 Fog-Set.
- **Erforderlich für `lightall`**:
  - Bis zu 7–8 Sampler-Bindings pro Draw-Call (`Diffuse`, `Lightmap`, `Normal`, `Deluxe`, `Specular`, `ShadowMask`, `CubeMap`, `Fog`).
  - Empfehlung: Separates `VkDescriptorSetLayout` für Material-Texturen (kombiniertes Multi-Binding-Set pro `shaderStage_t` oder Material-Cache) + globales Frame-/View-UBO (ViewOrigin, SunDir/Color, ShadowMVPs, ViewInfo, ToneMap-Parameter) + per-Draw Push-Constants / Dynamic-UBO (Model/MVP, NormalScale, SpecularScale, CubeMapInfo, LightVector).

### 7.2 Shader-Varianten & Specialization Constants (`shaders.cmake`)
- GL2 kompiliert zur Laufzeit hunderte GLSL-Permutationen per `#define`.
- Für Vulkan (`shaders.cmake` + `glslangValidator`):
  - **Kern-Shader** neu anlegen: `lightall.vert` / `lightall.frag`, `shadowfill.vert` / `shadowfill.frag`, `shadowmask.frag`, `depthblur.frag`, `pshadow.vert` / `pshadow.frag`, `ssao.frag`, `calclevels4x.frag`, `tonemap.frag`, `sunrays` / `bokeh.frag`, `depth_resolve.frag` (für MSAA-Depth).
  - **Kombinatorik begrenzen**: Nur strukturelle Unterschiede (z. B. Vertex-Input-Layout: Static vs. Morph vs. Skinned; LightType: Lightmap vs. LightVector vs. VertexLit) als separate SPIR-V-Varianten bauen; Feature-Toggles (`USE_NORMALMAP`, `USE_PARALLAXMAP`, `USE_RELIEFMAP`, `USE_PARALLAXMAP_SHADOWS`, `USE_SPECULARMAP`, `USE_DELUXEMAP`, `USE_CUBEMAP`, `USE_SHADOWMAP`, `SHADOWMAP_MODULATE`, `USE_PRIMARY_LIGHT`, `USE_PBR`, `GLOSS_TYPE`, `SHADOW_FILTER`) über **Vulkan Specialization Constants** zur Pipeline-Erstellungszeit spezialisieren.

### 7.3 Frame-Renderpass-Graph
Erweiterung der bisherigen Renderpass-Struktur (`main` → `bloom` → `gamma`) auf folgende Kette:
1. *(Einmalig bei Map-Load)*: Cubemap-Generierung (`6 × numCubemaps`).
2. **Sun Shadow Maps**: 4× Depth-Only-Passes (`sunShadowDepth[0..3]`).
3. **Projected Shadows**: Bis zu 16× Entity-Shadow-Passes (optional, falls aktiv).
4. **Depth Prepass**: Opaque + Alpha-Test-Geometrie → `depth` (+ MSAA-Depth-Resolve → `hdrDepth`).
5. **Shadow Mask**: Fullscreen-Pass (`hdrDepth` + `sunShadowDepth[0..3]` → `screenShadow`) + optional 2× `depthblur`.
6. **SSAO**: Fullscreen-Pass (`hdrDepth` → `quarter[0]`) + 2× `depthblur` → `screenSsao`.
7. **HDR Main Pass (`RGBA16F`)**: Sky, Opaque-Geometrie (`lightall` mit ShadowMask/SSAO/Cubemap/Normal/Parallax/Specular), Dlights, Translucent-Geometrie, Flares, Fog, Sun-Occlusion-Query.
8. **Sun Rays**: Sun-Mask → Quarter-Res Downsample → 2× Radial-Blur → Additives Compositing auf HDR-Buffer.
9. **Auto-Exposure**: `calclevels4x` → Mip-Reduktion bis 1×1 → Temporal-Blend in `calcLevels`.
10. **Final Post-Process → Swapchain**: Bloom (falls aktiv) + Tone Mapping (`calcLevels`) + Gamma + Greyscale + Dithering.

---

## 8. WoP-UI-Anpassungen (`code/ui/`)

Aktuell sperren mehrere Menü-Dateien Features explizit auf `"opengl2"`. Sobald Vulkan die jeweiligen Features unterstützt, müssen folgende Stellen auf `"opengl2"` **und** `"vulkan"` erweitert werden:

| Datei | Zeile(n) | Aktuelle Prüfung / Wirkung |
|---|---|---|
| `code/ui/ui_effects.c` | 202 | Graut den **Effects**-Tab aus, wenn `cl_renderer != "opengl2"` (steuert `r_hdr`, `r_ssao`, `r_autoExposure`, `r_normalMapping`, `r_specularMapping`, `r_parallaxMapping`, `r_deluxeMapping`, `r_sunShadows`, `r_sunlightMode`, `r_shadowFilter`, `r_shadowMapSize`, `r_drawSunRays`, `r_dlightMode`). |
| `code/ui/ui_display.c` | 174 | Graut den **Effects**-Button im Display-Menü aus. |
| `code/ui/ui_network.c` | 145 | Graut den **Effects**-Button im Network-Menü aus. |
| `code/ui/ui_sound.c` | 213 | Graut den **Effects**-Button im Sound-Menü aus. |
| `code/ui/ui_video.c` | 346, 693 | Graut **Effects** aus und unterscheidet MSAA-Cvar (`r_ext_framebuffer_multisample` bei `opengl2` vs. `r_ext_multisample` bei anderen Renderern). |

---

## 9. Cvar-Paritätsmatrix (GL2-Cvars im Überblick)

| Kategorie | GL2-Cvars | Status in Vulkan | Maßnahme |
|---|---|---|---|
| **HDR / Tonemap** | `r_hdr`, `r_postProcess`, `r_toneMap`, `r_autoExposure`, `r_cameraExposure`, `r_forceToneMap*`, `r_forceAutoExposure*` | `r_hdr` nur als `UNORM`, Rest fehlt | `RGBA16F`-HDR + Tonemap-/Auto-Exposure-Pässe implementieren |
| **Materialien** | `r_normalMapping`, `r_specularMapping`, `r_parallaxMapping`, `r_parallaxMapOffset`, `r_parallaxMapShadows`, `r_deluxeMapping`, `r_deluxeSpecular`, `r_baseNormalX/Y`, `r_baseParallax`, `r_baseSpecular`, `r_baseGloss`, `r_glossType`, `r_pbr` | Fehlt komplett | Material-Parser, Tangenten/Deluxemaps & `lightall`-Shader bauen |
| **Schatten** | `r_depthPrepass`, `r_sunShadows`, `r_sunlightMode`, `r_shadowFilter`, `r_shadowBlur`, `r_shadowMapSize`, `r_shadowCascadeZNear/ZFar/ZBias`, `r_forceSun*`, `r_pshadowDist` | Fehlt komplett | Depth-Prepass, 4-Kaskaden-CSM, ShadowMask, DepthBlur & PShadows bauen |
| **Umgebung / FX** | `r_ssao`, `r_drawSunRays`, `r_cubeMapping`, `r_cubemapSize`, `r_anaglyphMode`, `r_stereoEnabled` | Fehlt (Anaglyph auskommentiert) | SSAO, Sun-Rays + Occlusion-Queries, Cubemaps + DDS, Anaglyph-ColorMask |
| **Dynamic Lights** | `r_dlightMode` | Vorhanden (Quake3e-Semantik) | Material-BRDF in Dlight-Pass + Abgleich mit WoP-UI-Modi 0/1/2 |
| **Texturen / MSAA** | `r_ext_compressed_textures`, `r_floatLightmap`, `r_imageUpsample*`, `r_genNormalMaps`, `r_ext_framebuffer_multisample` | Nur `r_ext_multisample` aktiv | DDS/BC1–BC7, Float-Lightmaps, FCBI/Normalgen, MSAA-Cvar-Sync |
| **Debug / Misc** | `r_measureOverdraw`, `r_ignoreDstAlpha`, `exportCubemaps` | Fehlt | Optional nachziehen |

---

## 10. Empfohlene Umsetzungs-Roadmap (Phasen)

### Phase 1 – Fundament & Asset-Kompatibilität
1. `.mtr`-Laden in `tr_shader.c` aktivieren (sofort wirksam für `pad_skyboxes.mtr` & `wop_padpack-skyboxes.mtr`).
2. Vollständiges Parsing aller GL2-Keywords (`q3gl2_sun` inkl. `shadowScale`, `q3gl2_tonemap`, `stage`, `normalScale`, `parallaxDepth`, `specularReflectance`, `specularExponent`, `gloss`, `roughness`, `specularScale`, `vertexLit`/`exactVertexLit`, `$deluxemap`).
3. `r_hdr` in `vk.c` auf `VK_FORMAT_R16G16B16A16_SFLOAT` umstellen.
4. `r_ext_framebuffer_multisample`-Kompatibilität, `r_anaglyphMode` (`RC_COLORMASK` → `colorWriteMask`) und DDS/BC-Texturkompression (`tr_image_dds.c` + `VK_FORMAT_BC*`).

### Phase 2 – Material- & Beleuchtungs-Pipeline (`lightall`)
1. Vertex-Layout und VBOs um Tangenten (`vec4`) und Light-Direction (`vec3`) erweitern (BSP, Patches, MD3, MDR, IQM).
2. Deluxe-Map-Laden (`tr_bsp.c`) + automatische `_nh`/`_n`/`_s`-Erkennung & `CollapseStagesToLightall`.
3. Neues Material-Descriptor-Layout + `lightall.vert`/`.frag` (Normal, POM/Relief-Parallax + Self-Shadowing, Specular/Gloss/PBR, Deluxe, VertexLit) mit Vulkan Specialization Constants.
4. Integration von Normal-/Specular-BRDF in `r_dlightMode >= 1` sowie `r_genNormalMaps` / `r_imageUpsample`.

### Phase 3 – Depth-Prepass & Schatten
1. Depth-Prepass + MSAA-Depth-Resolve (`VK_KHR_depth_stencil_resolve` oder Resolve-Shader).
2. 4-Kaskaden-Sun-Shadowmaps (`shadowfill`), Screen-Space-`shadowmask` (PCF 0/1/2) und 2-Pass-`depthblur`.
3. `r_sunlightMode` 1 & 2 (`SHADOWMAP_MODULATE` / `USE_PRIMARY_LIGHT`) und `r_forceSun*` im `lightall`-Shader verdrahten.
4. Projected Entity Shadows (`pshadow`, `r_pshadowDist`) und optional Point-Light-Shadow-Cubemaps (`r_dlightMode 2`).

### Phase 4 – HDR-Post-Processing & Umgebungs-Effekte
1. Tone Mapping & Auto-Exposure (`calclevels4x`, Downscale-Kette, `tonemap`, `q3gl2_tonemap`, `r_cameraExposure`) sauber mit bestehendem Vulkan-Bloom/Gamma/Greyscale/Dither zusammenführen.
2. SSAO (`ssao` + `depthblur`).
3. Dynamic Sun Rays (`r_drawSunRays` inkl. Vulkan Occlusion Query Pool + Radial-Blur).
4. Cubemap-Rendering (`r_cubeMapping` 1/2, `exportCubemaps`, DDS-Caching, `EnvironmentBRDF`).

### Phase 5 – WoP-UI, Optimierung & Abnahme
1. `code/ui/` (`ui_effects.c`, `ui_display.c`, `ui_video.c`, `ui_sound.c`, `ui_network.c`) für `"vulkan"` freischalten.
2. Optional GPU-Skinning (IQM/MDR), GPU-Morphing (MD3) und GPU-Vertex-Deforms für bessere Performance in Shadow- & Depth-Passes.
3. Vulkan-Validation-Layer-Prüfung (0 Errors/Warnings) und A/B-Screenshot-Vergleich GL2 vs. Vulkan auf repräsentativen WoP-Maps (`wop_padshop`, `wop_airplane`, `wop_diner`, `wop_padgarden`).

---

## 11. Umsetzungsstatus

Alle fünf Phasen der GL2-Parität sind im Code umgesetzt:

- **Phase 1 – Fundament & Asset-Kompatibilität**: `.mtr`-Loading, GL2-Shader-Keywords (`q3gl2_sun`, `q3gl2_tonemap`, `stage`, Material-/Specular-/Parallax-Keywords, `vertexLit`, `$deluxemap`), `VK_FORMAT_R16G16B16A16_SFLOAT` HDR-Target, `r_ext_framebuffer_multisample`, `r_anaglyphMode` (`colorWriteMask`), DDS/BC1–BC7-Texturkompression.
- **Bereinigung**: Entfernen sämtlicher `USE_VULKAN`-Reste und toter GL1-Codepfade aus `code/renderer_vulkan/` sowie Behebung des BSP-VBO-Grid-LoD-Stiching-Fehlers (`tr.mapLoading`).
- **Phase 2 – Material- & Beleuchtungs-Pipeline (`lightall`)**: `tangent`/`lightdir` im Vertex-Layout und in Welt-VBOs, Deluxemaps, automatische `_nh`/`_n`/`_s`-Auflösung, `CollapseStagesToLightall`, 8-Binding-Material-Deskriptor, `lightall.vert`/`.frag`, Material-BRDF in `r_dlightMode >= 1`, `r_genNormalMaps`, `r_imageUpsample` (FCBI).
- **Phase 3 – Depth-Prepass & Schatten**: Opaque/ATest-Depth-Prepass, MSAA-Depth-Resolve, 4-Kaskaden-CSM-Sun-Shadows (`shadowfill`, `shadowmask` PCF 0/1/2, `depthblur`), `r_sunlightMode` 1 & 2, projizierte Entity-Schatten (`pshadow`).
- **Phase 4 – HDR-Post-Processing & Umgebungs-Effekte**: Filmic Tone Mapping & Auto-Exposure (`calclevels4x` 256→1 + Temporal Blend, `q3gl2_tonemap`, `r_cameraExposure`), SSAO (`ssao` + bilaterales `depthblur`), Dynamic Sun Rays (`sunrays_extract` + Radial-Blur), Cubemaps (`r_cubeMapping`, `exportCubemaps`, DDS-Caching, Parallax-Cubemap-Sampling + `EnvironmentBRDF`).
- **Phase 5 – WoP-UI**: Freischaltung des **Effects**-Menüs (`ui_effects.c`, `ui_display.c`, `ui_sound.c`, `ui_network.c`, `ui_video.c`) und MSAA-Handling für `"vulkan"`.

> **Hinweis zur Abnahme**: Build, QVM-Kompilierung (`qvm_ui`), UI-Unit-Tests (`woptest-ui`) sowie `ldd -r`-Symbolprüfungen werden automatisiert geprüft. In-Game-Laufzeitprüfungen (Vulkan Validation Layers und visueller A/B-Screenshot-Vergleich auf WoP-Maps) bleiben als manuelle GPU-/Display-Verifikation empfohlen.
