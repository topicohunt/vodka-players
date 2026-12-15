# Contributing to VODKA Players

English and Russian are welcome. Start with [open issues](https://github.com/topicohunt/vodka-players/issues). Small fixes and translations can go straight to a pull request. For a change to save paths or the session ABI, explain compatibility and recovery first.

## From fork to pull request

1. Fork the repository, clone your fork and create a branch from `main`.
2. Make one focused change. Read the [architecture](docs/ARCHITECTURE.md) and [build guide](docs/BUILD.md). Keep generated binaries, local paths and game material out of Git.
3. Add a regression test when fixing a bug. Run `bash scripts/build.sh` followed by `bash scripts/test.sh`. For text changes see [Localization](docs/LOCALIZATION.md).
4. Push your branch and open a pull request against `topicohunt/vodka-players:main`. Describe what changed, how to reproduce it, what you tested and what remains unverified. A short before-and-after recording helps with input and focus problems.

All original contributions are submitted under GPL-3.0-or-later. Retain upstream notices and include the origin and license of any new dependency. Do not submit game code, assets, save files, machine identifiers, private paths or credentials.

## Как помочь

Можно писать на русском. Для исправления сделайте форк, создайте отдельную ветку от `main` и добавьте тест, который воспроизводит проблему. Проверьте сборку и отправьте pull request в основную ветку. Опишите наблюдаемое поведение и укажите, запускали ли вы игру в Windows. Для изменения формата данных объясните, как сохранить совместимость с существующими профилями.

Keep discussions constructive. Focus on the behavior, include reproduction steps and respect other contributors. Follow [SECURITY.md](SECURITY.md) for sensitive reports.
