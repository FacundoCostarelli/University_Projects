# Política de seguridad

## Alcance

Este repositorio contiene el firmware del medidor, el visor de PC, los
protocolos de comunicación y la documentación del proyecto académico. La
política cubre vulnerabilidades que puedan afectar, entre otros aspectos:

- la ejecución o actualización del firmware STM32;
- la interpretación, integridad o autenticidad de las tramas recibidas por el
  visor;
- la exposición de credenciales, secretos o datos sensibles incluidos por
  error en el repositorio;
- las herramientas de desarrollo y los scripts distribuidos con el proyecto.

Los diseños analógicos, las placas y los ensayos de laboratorio también pueden
tener riesgos de seguridad o de operación. Los reportes sobre esos riesgos son
bienvenidos, aunque este proyecto no reemplaza una evaluación de seguridad
eléctrica ni una certificación para uso en instalaciones reales.

## Versiones soportadas

Las correcciones de seguridad se aplican prioritariamente a la rama `main` y se
publican en la última release versionada del visor de escritorio (`v1.x`).

| Versión o rama | Soporte de seguridad |
| --- | --- |
| `main` | Sí |
| Última release del visor (`v1.x`) | Sí |
| Releases anteriores, ramas de desarrollo y commits históricos | No garantizado |

Una corrección incorporada a `main` puede requerir actualizar tanto el firmware
como el visor de PC. No se garantiza el backport a ramas antiguas.

## Reportar una vulnerabilidad

### Canal preferido

Use un **reporte privado de vulnerabilidad de GitHub** desde la pestaña
**Security** del repositorio:

<https://github.com/ebelmonteutn/power-meter/security/advisories/new>

No publique los detalles de una vulnerabilidad en un issue, discusión, pull
request o comentario público antes de que el equipo pueda analizarla.

Si el formulario privado no estuviera disponible, contacte de forma privada a
los mantenedores a través de sus perfiles de GitHub e indique que se trata de
un reporte de seguridad. No incluya los detalles técnicos en un canal público.

### Información que debe incluir

Para poder reproducir y evaluar el problema, incluya, cuando sea posible:

- una descripción clara del impacto y del componente afectado;
- la rama, commit o versión utilizada;
- los pasos mínimos para reproducirlo;
- una prueba de concepto segura, sin datos reales ni credenciales;
- registros, capturas o archivos de prueba sanitizados;
- una evaluación inicial de la severidad y de las condiciones necesarias para
  explotar el problema.

No envíe tokens, contraseñas, claves privadas, números de serie ni datos
personales reales. Reemplácelos por valores ficticios antes de adjuntar
archivos.

## Proceso de respuesta

El equipo procurará:

1. confirmar la recepción del reporte dentro de los **7 días corridos**;
2. informar si el reporte fue aceptado, requiere más información o no se
   considera una vulnerabilidad dentro del alcance;
3. coordinar con la persona reportante la divulgación pública y la fecha de
   publicación de la corrección, cuando corresponda;
4. acreditar a la persona reportante en el aviso público si lo autoriza.

Los tiempos pueden variar porque se trata de un proyecto académico mantenido
por un equipo pequeño. No se garantiza una recompensa económica.

## Divulgación coordinada

Solicitamos mantener la información privada hasta que exista una corrección o
hasta que los mantenedores acuerden otra fecha de divulgación. Una vez
resuelto el problema, se documentarán el impacto, las versiones afectadas y
la corrección aplicable sin publicar información sensible ni instrucciones de
explotación innecesarias.

Los reportes de comportamiento inseguro que no constituyan una vulnerabilidad
también son útiles y serán evaluados, aunque pueden seguir un proceso distinto
al descrito aquí.

## Controles requeridos del repositorio

La publicación de releases requiere completar en GitHub la configuración que no
puede versionarse:

- Crear el environment `release` y exigir aprobación de al menos un
  responsable antes de ejecutar el job `publish`.
- Proteger los tags `v*` mediante un ruleset y limitar quién puede crearlos.
- Proteger `main` con pull request obligatorio, revisión aprobada y los checks
  de CI y CodeQL.
- Mantener habilitados Dependabot para dependencias Python y GitHub Actions,
  además de secret scanning y push protection.

Mientras Code scanning esté deshabilitado, el workflow `CodeQL` conserva los
resultados SARIF como artefactos de cada ejecución, pero no puede registrarlos
como alertas ni usarlos como check de seguridad. Activá Code scanning en
**Settings > Code security and analysis** para habilitar esa integración.
