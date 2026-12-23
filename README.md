# xdBot para GD 2.2091

Port no oficial de [xdBot](https://github.com/ZiLko/xdBot), de **Zilko**, a Geometry Dash 2.2091 y Geode v6 (Windows y Android). Es una versión alpha.

## Instalar

Descarga `zilko.xdbot.geode` de la [dev release](https://github.com/olinghbu/xdBot-2.2091/releases/tag/dev) e instálalo desde Geode (6.1.0 o superior).

A partir de la v3.0.0-alpha.1 el mod se actualiza solo: busca versiones nuevas al abrir el juego y las aplica al reiniciarlo. Se puede desactivar con el ajuste "Auto Update".

## Publicar una versión

Sube `version` en `mod.json`, añade los cambios a `changelog.md` y haz push a `main`. GitHub Actions compila y actualiza la pre-release `dev`, que es la que lee el autoactualizador.

## Créditos

- Zilko: creador de xdBot.
- slideglide y Function f(x): port de la comunidad a Geode v5 (v2.5.0), en el que se basa este.
