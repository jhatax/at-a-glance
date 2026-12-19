# -*- mode: python; -*-

import json
import os.path
import re
import subprocess
import zipfile

top = '.'
out = 'build'


def options(ctx):
    ctx.load('pebble_sdk')


def configure(ctx):
    ctx.load('pebble_sdk')


def minify_js(script, uglifyjs):
    return subprocess.run(
        ['node', uglifyjs, '--compress', '--mangle', '--no-module',
         '--comments', '/@license|@preserve|^!/'],
        input=script,
        encoding='utf-8',
        stdout=subprocess.PIPE,
        check=True,
    ).stdout.rstrip('\n')


def minify_clay_settings_script(bundle_js, uglifyjs):
    # Clay embeds its settings page in an escaped HTML string.
    maps = list(re.finditer(
        rb'(?<=\\n)//# sourceMappingURL=data:application/json;charset=utf-8;base64,'
        rb'[A-Za-z0-9+/]+={0,2}(?=</script></body></html>")',
        bundle_js,
    ))
    if len(maps) != 1:
        raise ValueError(f'Expected one embedded Clay settings source map, found {len(maps)}')
    source_map, = maps

    opening = b'</form><script>'
    if bundle_js.count(opening) != 1:
        raise ValueError('Expected one script after the Clay settings form')
    start = bundle_js.index(opening) + len(opening)
    if start >= source_map.start() or bundle_js.find(b'</script>', start) != source_map.end():
        raise ValueError('Clay settings script boundaries do not enclose its source map')

    script = json.loads(b'"' + bundle_js[start:source_map.start()] + b'"')
    minified = minify_js(script, uglifyjs)
    if not minified or '</script' in minified.lower():
        raise ValueError('Minified Clay settings script cannot be embedded in HTML')

    encoded = json.dumps(minified)[1:-1].encode('ascii')
    return bundle_js[:start] + encoded + bundle_js[source_map.end():]


def create_publish_bundle(task):
    uglifyjs = task.inputs[1].abspath()
    with zipfile.ZipFile(task.inputs[0].abspath()) as source:
        bundle_js = minify_clay_settings_script(source.read('pebble-js-app.js'), uglifyjs)
        publish_js = minify_js(bundle_js.decode('utf-8'), uglifyjs).encode('utf-8')

        with zipfile.ZipFile(task.outputs[0].abspath(), 'w') as target:
            target.comment = source.comment
            for entry in source.infolist():
                if entry.filename == 'pebble-js-app.js':
                    target.writestr(entry, publish_js)
                elif entry.filename != 'pebble-js-app.js.map':
                    target.writestr(entry, source.read(entry))


def build(ctx):
    ctx.load('pebble_sdk')

    build_worker = os.path.exists('worker_src')
    binaries = []

    cached_env = ctx.env
    for platform in ctx.env.TARGET_PLATFORMS:
        ctx.env = ctx.all_envs[platform]
        # ctx.env.append_value('DEFINES', ['ATAGLANCE_DEBUG=1'])
        ctx.set_group(ctx.env.PLATFORM_NAME)
        app_elf = '{}/pebble-app.elf'.format(ctx.env.BUILD_DIR)
        app_sources = ctx.path.ant_glob([
            'src/c/**/*.c',
            'src/modules/**/*.c',
        ])
        ctx.pbl_build(source=app_sources,
                      target=app_elf,
                      bin_type='app')

        if build_worker:
            worker_elf = '{}/pebble-worker.elf'.format(
                ctx.env.BUILD_DIR)
            binaries.append({
                'platform': platform,
                'app_elf': app_elf,
                'worker_elf': worker_elf,
            })
            worker_sources = ctx.path.ant_glob('worker_src/c/**/*.c')
            ctx.pbl_build(source=worker_sources,
                          target=worker_elf,
                          bin_type='worker')
        else:
            binaries.append({'platform': platform, 'app_elf': app_elf})
    ctx.env = cached_env

    ctx.set_group('bundle')
    ctx.pbl_bundle(
        binaries=binaries,
        js=ctx.path.ant_glob([
            'src/pkjs/**/*.js',
            'src/pkjs/**/*.json',
            'src/common/**/*.js',
            'node_modules/pebble-clay/**/*.js',
        ]),
        js_entry_file='src/pkjs/index.js',
    )

    bundle = ctx.path.get_bld().make_node(ctx.env.BUNDLE_NAME)
    uglifyjs = ctx.path.find_resource('node_modules/uglify-js/bin/uglifyjs')
    if uglifyjs is None:
        ctx.fatal('Install the publish minifier with npm ci')
    ctx(rule=create_publish_bundle,
        source=[bundle, uglifyjs, ctx.path.find_resource('package-lock.json'),
                ctx.path.find_resource('wscript')],
        target=bundle.change_ext('-publish.pbw'))
