#!/usr/bin/env python3
"""Offline Chromium E2E against native production HTTP handlers.
Fetch transport, motor and EEPROM are simulated; UI/handlers/core are real.
Requires: cmake --build build/native, pip install playwright, installed Chromium.
No device access, firmware upload or real motor operation.
"""
import argparse
import json
from pathlib import Path
import shutil
import subprocess
from urllib.parse import urlencode
from playwright.sync_api import sync_playwright, expect

ROOT = Path(__file__).resolve().parents[1]

class Firmware:
    def __init__(self, executable):
        self.proc = subprocess.Popen([str(executable)], stdin=subprocess.PIPE,
            stdout=subprocess.PIPE, text=True, encoding='utf-8', bufsize=1)
    def command(self, line):
        self.proc.stdin.write(line + '\n')
        self.proc.stdin.flush()
        reply = self.proc.stdout.readline()
        if not reply:
            raise RuntimeError('Native firmware bridge terminated')
        code, body = reply.rstrip('\n').split('\t', 1)
        return int(code), body
    def get(self, path):
        code, body = self.command(f'GET\t{path}\t')
        assert code == 200, body
        return json.loads(body)
    def post(self, path, form):
        return self.command(f'POST\t{path}\t{urlencode(form)}')
    def fetch(self, path, method, body):
        code, response = self.command(f'{method}\t{path}\t{body}')
        return {'status': code, 'body': response}
    def close(self):
        self.proc.stdin.close()
        try:
            self.proc.wait(timeout=5)
        except subprocess.TimeoutExpired:
            self.proc.kill()
            self.proc.wait()


def run(width, out, executable, chromium):
    firmware = Firmware(executable)
    try:
        with sync_playwright() as pw:
            browser = pw.chromium.launch(executable_path=chromium, headless=True,
                args=['--no-sandbox', '--disable-dev-shm-usage'])
            page = browser.new_page(viewport={'width': width, 'height': 900}, device_scale_factor=1)
            errors = []
            page.on('pageerror', lambda exc: errors.append(str(exc)))
            page.on('dialog', lambda dialog: dialog.accept())
            page.expose_function('__reefFetch', firmware.fetch)
            adapter = """<script>
              window.fetch = async (path, options={}) => {
                const reply = await window.__reefFetch(String(path), options.method || 'GET',
                  options.body ? String(options.body) : '');
                return new Response(reply.body, {status:reply.status,
                  headers:{'Content-Type':'application/json'}});
              };
            </script>"""
            html = (ROOT / 'web/index.html').read_text(encoding='utf-8')
            html = html.replace('<head>', '<head>' + adapter, 1)
            page.set_content(html)
            page.wait_for_function('profilesState?.shared_zone_plan === true')
            expect(page.locator('#sharedPlanOpen')).to_be_enabled()
            page.locator('#sharedPlanOpen').click()
            page.locator('#sharedPlanLeft').fill('-60')
            page.locator('#sharedPlanRight').fill('60')
            page.locator('#sharedPlanCount').select_option('4')
            for i, icon in enumerate([6, 0, 7, 4], 1):
                page.locator(f'#sharedPlanIcon{i}').select_option(str(icon))
            expect(page.locator('#sharedPlanSave')).to_be_enabled()
            page.locator('#sharedPlanEditor').screenshot(path=str(out / f'shared-plan-{width}.png'))
            page.locator('#sharedPlanSave').click()
            expect(page.locator('#sharedPlanEditor')).to_be_hidden()
            doc = firmware.get('/api/v1/profiles')
            assert doc['zone_plan']['count'] == 4 and doc['plan_revision'] == 2
            assert doc['profiles'][0]['active_mask'] == 1
            assert doc['profiles'][0]['zones']['speeds'] == [12, 12, 12, 12]
            # Use visible buttons and fields, not direct writes, to create two profiles.
            page.locator('#profileCards article').nth(0).get_by_role('button', name='Bearbeiten', exact=True).click()
            page.locator('#profileName').fill('Riff stark')
            page.locator('#profileIcon').select_option('6')
            for i, speed in enumerate([3, 6, 9, 12], 1):
                page.locator(f'#profileZoneSpeed{i}').fill(str(speed))
            page.locator('#profileZoneButtons button').nth(1).click()
            expect(page.locator('#profileCount')).to_be_hidden()
            expect(page.locator('#profileZoneIcon1')).to_be_hidden()
            page.locator('#profileEditor').screenshot(path=str(out / f'profile-editor-{width}.png'))
            page.locator('#profileSaveBtn').click()
            expect(page.locator('#profileEditor')).to_be_hidden()
            page.locator('#profileCards article').nth(1).get_by_role('button', name='+ Profil einrichten', exact=True).click()
            page.locator('#profileName').fill('Riff ruhig')
            page.locator('#profileIcon').select_option('3')
            # The second profile clones mask 1+2; change to zone 3+4.
            for i in [0, 1, 2, 3]:
                page.locator('#profileZoneButtons button').nth(i).click()
            page.locator('#profileZoneSpeed3').fill('2')
            page.locator('#profileZoneSpeed4').fill('4')
            page.locator('#profileSaveBtn').click()
            expect(page.locator('#profileEditor')).to_be_hidden()
            doc = firmware.get('/api/v1/profiles')
            assert doc['profiles'][0]['zones']['speeds'] == [3, 6, 9, 12]
            assert doc['profiles'][1]['zones']['speeds'] == [3, 6, 2, 4]
            assert [doc['profiles'][i]['active_mask'] for i in (0, 1)] == [3, 12]
            assert doc['profiles'][0]['zone_icon_ids'] == doc['profiles'][1]['zone_icon_ids']
            assert doc['profiles'][1]['icon_id'] == 3
            page.locator('#profileCards article').nth(1).get_by_role('button', name='Manuell w\u00e4hlen', exact=True).click()
            page.wait_for_function('profilesState.active_profile === 2')
            assert firmware.get('/api/v1/status')['armed'] is False
            active = firmware.get('/api/v1/zones')
            assert active['config']['left_deg'] == 0 and active['config']['right_deg'] == 60
            assert active['zones']['speeds'][:2] == [2, 4]
            # Shared change preserves both sets of speeds; removing final active zone is impossible.
            page.locator('#sharedPlanOpen').click()
            page.locator('#sharedPlanCount').select_option('2')
            expect(page.locator('#sharedPlanSave')).to_be_disabled()
            assert 'Profil 2' in page.locator('#sharedPlanValidation').inner_text()
            page.locator('#sharedPlanCount').select_option('4')
            page.locator('#sharedPlanBoundary1').fill('-35')
            page.locator('#sharedPlanIcon1').select_option('7')
            page.locator('#sharedPlanSave').click()
            expect(page.locator('#sharedPlanEditor')).to_be_hidden()
            after = firmware.get('/api/v1/profiles')
            for i in (0, 1):
                assert after['profiles'][i]['zones']['speeds'] == doc['profiles'][i]['zones']['speeds']
                assert after['profiles'][i]['zones']['boundaries'] == [-35, 0, 30]
                assert after['profiles'][i]['zone_icon_ids'][0] == 7
            # Real API rejects stale data and independent geometry, without mutating state.
            plan_form = {'left': -60, 'right': 60, 'count': 4, 'boundary1': -35,
                'boundary2': 0, 'boundary3': 30, 'confirmed': 1, 'plan_revision': 2,
                **{f'zone_icon{i + 1}': icon for i, icon in enumerate(after['zone_plan']['zone_icon_ids'])}}
            code, _ = firmware.post('/api/v1/zone-plan', plan_form)
            assert code == 409
            assert firmware.get('/api/v1/profiles')['plan_revision'] == after['plan_revision']
            # Simulated loss of volatile state: canonical layout/profile speeds survive EEPROM reload.
            code, _ = firmware.command('REBOOT')
            assert code == 200
            page.close()
            page = browser.new_page(viewport={'width': width, 'height': 900}, device_scale_factor=1)
            page.on('pageerror', lambda exc: errors.append(str(exc)))
            page.on('dialog', lambda dialog: dialog.accept())
            page.expose_function('__reefFetch', firmware.fetch)
            page.set_content(html)
            page.wait_for_function('profilesState?.shared_zone_plan === true')
            rebooted = firmware.get('/api/v1/profiles')
            assert rebooted['zone_plan'] == after['zone_plan']
            for i in (0, 1):
                assert rebooted['profiles'][i]['zones']['speeds'] == after['profiles'][i]['zones']['speeds']
            assert page.evaluate('document.documentElement.scrollWidth <= window.innerWidth + 1')
            assert not errors, errors
            page.locator('#flowWorkspace').screenshot(path=str(out / f'profiles-overview-{width}.png'))
            browser.close()
        print(f'PASS Chromium {width}px: shared plan, two independent profiles, read-only geometry, icons, no arm, last-active-zone guard, stale write, EEPROM reboot, no JS exceptions')
    finally:
        firmware.close()

if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('--binary', type=Path, default=ROOT / 'build/native/reef_browser_bridge')
    parser.add_argument('--out', type=Path, default=ROOT / 'build/browser-shared-zones')
    parser.add_argument('--chromium', default=shutil.which('chromium'))
    args = parser.parse_args()
    if not args.chromium:
        parser.error('Chromium missing; pass --chromium /path/to/chromium')
    args.out.mkdir(parents=True, exist_ok=True)
    for width in (390, 1280):
        run(width, args.out, args.binary, args.chromium)
