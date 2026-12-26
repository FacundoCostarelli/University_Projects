# Automatización del ciclo de releases

## Objetivo

Reducir el trabajo manual y hacer que el proceso de publicación sea reproducible antes de incorporar más plataformas, paquetes o colaboradores.

## Estado actual

El flujo actual funciona para un proyecto pequeño, pero presenta estos límites:

- El versionado y la creación de tags se hacen manualmente.
- Un tag dispara directamente el build y la publicación.
- Las plataformas están definidas en una matriz fija.
- Las dependencias bloqueadas requieren actualización manual.
- No existe una validación previa obligatoria de todos los artefactos.
- El build y la publicación están acoplados en el mismo workflow.
- Un fallo de publicación puede dejar una release creada pero incompleta.

## Arquitectura objetivo

```text
PR
  -> CI (tests, lint, dependencias y builds)
  -> merge
  -> Release Please crea PR de versión y changelog
  -> merge del PR de versión
  -> tag
  -> builds paralelos por plataforma
  -> validación de artefactos
  -> publicación atómica de la release
```

## Plan de mejora

### 1. Separar CI y release

- Ejecutar tests, lint, validación de dependencias y builds en cada PR.
- Reservar la publicación para una release validada.
- Evitar que el workflow de release sea el lugar donde se descubren errores de compilación.

### 2. Automatizar versiones y changelog

- Adoptar Conventional Commits.
- Evaluar Release Please como primera opción.
- Generar automáticamente el changelog, el PR de versión y los tags.
- Validar que la versión del tag coincida con la versión mostrada por la aplicación.

### 3. Hacer la publicación atómica

- Construir Linux y Windows en paralelo.
- Generar y verificar `SHA256SUMS`.
- Validar que todos los artefactos esperados existan antes de publicar.
- Crear la release incluyendo los assets en la misma operación, para evitar problemas con releases inmutables.
- No publicar si falla cualquier plataforma.

### 4. Gestionar dependencias de forma reproducible

- Mantener los archivos `requirements.in` como fuente declarativa.
- Regenerar `requirements-build.txt` automáticamente con hashes.
- Ejecutar una comprobación de instalación con `--require-hashes` en CI.
- Detectar dependencias transitivas faltantes antes de crear un tag.

### 5. Agregar validaciones previas al release

- Comprobar nombres y extensiones de los artefactos.
- Verificar tamaños mínimos y hashes.
- Ejecutar un smoke test de cada binario cuando sea posible.
- Conservar los artefactos de CI aunque falle la publicación para facilitar el diagnóstico.

### 6. Parametrizar los workflows

- Mantener plataformas y versiones en una matriz.
- Centralizar nombres, rutas y versiones de runtime en variables.
- Convertir el build en un workflow reutilizable.
- Permitir añadir macOS u otras aplicaciones sin duplicar la lógica.

### 7. Mejorar trazabilidad y controles

- Generar notas de release a partir de los commits.
- Conservar checksums y metadatos de cada artefacto.
- Usar environments protegidos para producción.
- Requerir aprobación manual únicamente en la etapa final, si el riesgo lo justifica.
- Mantener permisos mínimos (`contents: read` para builds y `contents: write` solo para publicar).

## Orden recomendado de implementación

1. Separar build/validación de publicación.
2. Hacer atómica la creación de la release con todos sus assets.
3. Añadir smoke tests y validación de artefactos.
4. Automatizar la regeneración y comprobación de dependencias.
5. Parametrizar y reutilizar el workflow de build.
6. Incorporar Release Please y Conventional Commits.
7. Añadir una etapa de aprobación protegida si el proyecto lo necesita.

## Criterio de éxito

El proceso debe permitir crear una nueva versión mediante un cambio de versión revisable, sin editar manualmente múltiples workflows ni subir assets a mano. Si una plataforma falla, no debe publicarse una release parcial y el diagnóstico debe contar con logs y artefactos suficientes.
