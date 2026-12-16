# -*- coding: utf-8 -*-

"""Generate GitHub release downloads and changesets."""

import argparse
import json
import os
import re
import shutil
from pathlib import Path
from urllib.parse import quote


TARGETS = (
    ('i386', 'i386'),
    ('MIPS', 'mips'),
    ('PowerPC', 'ppc'),
    ('Alpha', 'alpha'),
)
PORT_INSTALLER_NAMES = {'palemoon': 'oldmoon'}


def badge(filename, repository, tag):
    """Create a Shields.io link for a release asset.

    :param filename: Name of the release asset.
    :param repository: GitHub repository in owner/name form.
    :param tag: Release tag.
    :returns: Markdown for the download badge.
    """
    asset_url = (
        f'https://github.com/{repository}/releases/download/'
        f'{quote(tag, safe="")}/{quote(filename, safe="")}'
    )
    return (
        f'[![{filename}]'
        f'(https://img.shields.io/badge/download-file-blue)]({asset_url})'
    )


def exactly_one(files, description):
    """Return the only matching file.

    :param files: Candidate asset names.
    :param description: Asset description for an error message.
    :returns: The matching filename.
    :raises ValueError: If the list does not contain one file.
    """
    if len(files) != 1:
        raise ValueError(
            f'Expected one {description}, found {len(files)}'
        )
    return files[0]


def changelog_section(lines, version):
    """Return a version section from CHANGELOG.md.

    :param lines: Lines from CHANGELOG.md.
    :param version: Section name without brackets.
    :returns: Section contents, or None if the section is absent.
    """
    heading = re.compile(
        rf'## \[{re.escape(version)}\](?: - .+)?'
    )
    start = next(
        (index for index, line in enumerate(lines) if heading.fullmatch(line)),
        None,
    )
    if start is None:
        return None
    end = next(
        (
            index
            for index in range(start + 1, len(lines))
            if lines[index].startswith('## ')
        ),
        len(lines),
    )
    return '\n'.join(lines[start + 1:end]).strip()


def has_changes(section):
    """Check whether a changelog section contains changes.

    :param section: Changelog section contents, or None.
    :returns: True if the section has text other than headings.
    """
    return bool(section) and any(
        line.strip() and not line.lstrip().startswith('#')
        for line in section.splitlines()
    )


def main():
    """Create the release notes and copy selected release assets."""
    parser = argparse.ArgumentParser()
    parser.add_argument('artifacts', type=Path)
    parser.add_argument('assets', type=Path)
    parser.add_argument('notes', type=Path)
    parser.add_argument('changelog', type=Path)
    args = parser.parse_args()

    repository = os.environ['GITHUB_REPOSITORY']
    tag = os.environ['GITHUB_REF_NAME']
    if not tag.startswith('v'):
        raise ValueError(f'Unexpected release tag: {tag}')
    version = tag[1:]

    changelog = args.changelog.read_text(encoding='utf-8').splitlines()
    release_changes = changelog_section(changelog, version)
    unreleased_changes = changelog_section(changelog, 'Unreleased')
    if unreleased_changes is None:
        raise ValueError('CHANGELOG.md has no Unreleased section')
    has_unreleased = has_changes(unreleased_changes)
    if not has_changes(release_changes) and not has_unreleased:
        raise ValueError(f'CHANGELOG.md has no changes for release {version}')

    ports = json.loads(os.environ['PORTS'])
    if not isinstance(ports, list) or not ports:
        raise ValueError('PORTS must be a non-empty JSON list')

    files = sorted(
        path for path in args.artifacts.iterdir() if path.is_file()
    )
    names = [path.name for path in files]
    linux_package = exactly_one(
        [
            name for name in names
            if name.startswith('nt31-sdk-')
            and name.endswith('-linux-x86_64.sh')
        ],
        'Linux x86_64 package',
    )
    host_installers = {
        arch: exactly_one(
            [
                name for name in names
                if name.startswith('nt31-sdk-')
                and name.endswith(f'-nt3-{arch}-setup.exe')
            ],
            f'{arch} toolchain installer',
        )
        for arch in ('i386', 'mips', 'ppc', 'alpha')
    }
    windows_installer = exactly_one(
        [
            name for name in names
            if name.startswith('nt31-sdk-')
            and name.endswith('-windows-x86_64-setup.exe')
        ],
        'Windows x86_64 toolchain installer',
    )

    port_installers = {}
    selected = {
        linux_package,
        windows_installer,
        *host_installers.values(),
    }
    for port in ports:
        installer_name = PORT_INSTALLER_NAMES.get(port, port)
        port_installers[port] = {}
        for label, arch in TARGETS:
            matches = [
                name for name in names
                if name.startswith(f'{installer_name}-')
                and name.endswith(f'-nt3-{arch}-setup.exe')
            ]
            port_installers[port][label] = matches
            selected.update(matches)

    args.assets.mkdir(parents=True, exist_ok=True)
    for path in files:
        if path.name in selected:
            shutil.copy2(path, args.assets / path.name)

    output_path = Path(os.environ['GITHUB_OUTPUT'])
    with output_path.open('a', encoding='utf-8') as output:
        value = 'true' if has_unreleased else 'false'
        output.write(f'unreleased={value}\n')

    def link(filename):
        """Create a download badge for a release asset."""
        return badge(filename, repository, tag)

    toolchain_downloads = [
        link(linux_package),
        link(windows_installer),
    ]
    toolchain_row = [
        '<br>'.join(toolchain_downloads),
        *(link(host_installers[arch]) for _, arch in TARGETS),
    ]
    lines = []
    if has_unreleased:
        if release_changes is None:
            warning = (
                f'> **Unstable prerelease:** No `{version}` changelog '
                'section exists. This release includes the current '
                '`Unreleased` changes and is marked as a prerelease.'
            )
        else:
            warning = (
                '> **Unstable prerelease:** This release includes changes '
                'still listed under `Unreleased` and is marked as a '
                'prerelease.'
            )
        lines.extend([warning, ''])
    lines.extend(
        [
            '## NT 3.1 Toolchain',
            '',
            '| x86_64 | i386 | MIPS | PowerPC | Alpha |',
            '| --- | --- | --- | --- | --- |',
            f"| {' | '.join(toolchain_row)} |",
            '',
            '---',
            '',
            '## Ports',
            '',
            '| Port | i386 | MIPS | PowerPC | Alpha |',
            '| --- | --- | --- | --- | --- |',
        ]
    )
    for port in ports:
        downloads = [
            '<br>'.join(link(name) for name in port_installers[port][label])
            or '—'
            for label, _ in TARGETS
        ]
        lines.append(f"| `{port}` | {' | '.join(downloads)} |")
    lines.extend(['', '---', ''])
    if has_changes(release_changes):
        lines.extend(
            [
                f'## Changes in {version}',
                '',
                *release_changes.splitlines(),
                '',
            ]
        )
    if has_unreleased:
        lines.extend(
            [
                '## Unreleased changes included',
                '',
                *unreleased_changes.splitlines(),
                '',
            ]
        )
    lines.extend(
        [
            f'[Changelog](https://github.com/{repository}/blob/'
            f'{quote(tag, safe="")}/CHANGELOG.md)',
            '',
        ]
    )
    args.notes.write_text('\n'.join(lines), encoding='utf-8')


if __name__ == '__main__':
    main()
