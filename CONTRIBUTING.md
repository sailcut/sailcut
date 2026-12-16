# Contributing to Sailcut CAD

Thank you for your interest in improving Sailcut CAD! This document describes
how changes are expected to be made, whether they are written by hand or with
the help of a tool.

## Getting started

Build Sailcut CAD as described in the [README](README.md), then run the tests:

```shell
make check
```

Work on a branch and open a pull request against `main`.

## Code style

**Readable code is a key goal.** Prefer plain constructs over compact or clever
code, and leave the code you change easier to understand than you found it.

- Avoid redundant code. Look for existing code to reuse before writing more, and
  check whether the code you change needs refactoring to remove duplication.
- Prefer a plain function to a class when there is no state to keep.
- Avoid boolean arguments when the call does not explain itself, as they are a
  [known trap](https://wiki.qt.io/API_Design_Principles#The_Boolean_Parameter_Trap).
  Use an enum instead: `exportDialog(sail, dxf3d, ONE_FILE_PER_PANEL)` rather
  than `exportDialog(sail, dxf3d, true)`.
- Do not mix user interface code with calculations, file formats or file
  access. In particular, `geocpp` and `sailcpp` do not depend on Qt.

Sort member functions alphabetically within each section of a class, after the
constructors and destructor. Place a setter right after its getter. Define
functions in the same order as they are declared.

Do not reorder existing functions unless that is the purpose of the change.

Format the code using `clang-format` 19, which applies the rules of the
`.clang-format` file:

```shell
git ls-files '*.cpp' '*.h' | xargs clang-format-19 -i
```

Commits which only format the code are listed in `.git-blame-ignore-revs`. To
make `git blame` skip them:

```shell
git config blame.ignoreRevsFile .git-blame-ignore-revs
```

## Comments

Write comments as sentences: start with a capital letter and end with a full
stop. Put them on their own line above the code, not at the end of a line of
code, otherwise editing the comment looks like a code change.

Keep comments short, typically one or two lines, and state the reason when it
is not obvious from the code.

Describe what the code does, not what it does not do or used to do. The reason
for a change belongs in the commit message.

Many existing comments do not follow these rules yet. Update the ones around
the code you change.

## Tests

Code changes must come with tests, which are in the `tests` directory.

The expected shape of the panels of the sample sails is stored in
`tests/sailcpp/layouts`. If you change a layout on purpose, update these files
then check that their differences are the ones you expect:

```shell
UPDATE_LAYOUTS=1 make check
```

## Translations

Make every text which users can see translatable. A pull request which adds or
changes such a text also translates it into all the languages in `src/ts`.

Update the translation files using Qt's `lupdate`, then fill in the entries
which are marked as `unfinished`, for instance with Qt Linguist:

```shell
src/ts/refresh
```

If you are not sure about a translation, leave it marked as `unfinished` and
say so in your pull request.

## Before submitting

**Review your changes critically.** Look for side effects on other parts of the
code, and for anything which could be simpler.

Keep each commit to a single purpose, so that it can be reviewed and reverted on
its own.

The subject line of the commit message states what the commit does in the
imperative. The body explains *why* the change is needed; do not describe what a
reader can see in the diff. Reference GitHub issues at the end of the message,
using `Fixes: #N` if the commit fully resolves the issue and `See: #N`
otherwise.

The `ChangeLog` is written at release time, so do not update it in your pull
request.
