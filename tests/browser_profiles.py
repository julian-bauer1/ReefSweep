#!/usr/bin/env python3
"""Optional real-browser regression. Install Playwright + Chromium beforehand.

python tests/browser_profiles.py
REEF_CHROMIUM_PATH=/path/to/chromium python tests/browser_profiles.py
Screenshots are optional and only written to the caller-selected QA directory.
This tests the actual bundled HTML with an in-memory API fixture; no network
connections are made. Fetch is bridged to Python before the page scripts run.
"""
import argparse
import copy
import os
from pathlib import Path
from urllib.parse import parse_qs, urlparse
from playwright.sync_api import sync_playwright

ROOT = Path(__file__).resolve().parents[1]

def fixture():
    def profile(i, name, speed, mask):
        return {'id': i, 'configured': True, 'name': name,
                'motion': {'left_deg': -90, 'right_deg': 90, 'speed_deg_s': speed,
                           'accel_deg_s2': 40, 'dwell_ms': 500},
                'zones': {'count': 5, 'boundaries': [-54, -18, 18, 54],
                          'speeds': [speed] * 5, 'pauses': [0] * 4},
                'active_mask': mask}
    return {'ok': True, 'profiles': [profile(1, 'Profil 1 · Tag', 12, 7),
            profile(2, 'Profil 2 · Nacht', 6, 24),
            {'id': 3, 'configured': False, 'name': 'Profil 3'},
            {'id': 4, 'configured': False, 'name': 'Profil 4'}],
            'active_profile': 1, 'selected_profile': 1, 'pending_profile': 0,
            'revision': 1, 'time_valid': True, 'local_minute': 600,
            'timezone': 'Europe/Berlin', 'safety_min_deg': -90, 'safety_max_deg': 90,
            'save_pending': False, 'save_failed': False,
            'schedule': {'enabled': False, 'entries': [
                {'start_minute': 480, 'end_minute': 1200, 'profile_id': 1},
                {'start_minute': 1200, 'end_minute': 480, 'profile_id': 2}]}}


def exercise(browser, width, screenshots):
    page = browser.new_page(viewport={'width': width, 'height': 900}, locale='de-DE')
    errors = []
    page.on('pageerror', lambda err: errors.append(str(err)))
    doc = fixture()
    posts = []
    requests = []
    status = {'ok': True, 'firmware': '0.8.1-dev', 'mode': 'AUTO', 'armed': True,
              'position_deg': 0, 'manual_target_deg': 0, 'motion_state': 'MOVING_RIGHT',
              'pulse_us': 1500, 'velocity_deg_s': 12, 'feed_remaining_ms': 0,
              'free_heap': 38000, 'network_mode': 'AP+STA', 'sta_connected': True,
              'sta_ip': '192.0.2.1', 'ap_active': False, 'ap_remaining_ms': 0,
              'hostname': 'reef', 'ip': '192.0.2.1', 'wifi_ssid': 'Home',
              'local_time': '2026-10-30 10:00:00 CET', 'time_valid': True,
              'save_pending': False, 'save_failed': False, 'zone_count': 5,
              'zone_index': 1, 'autostart': True, 'config': copy.deepcopy(doc['profiles'][0]['motion'])}

    def api_request(url, method, body):
        path = urlparse(url).path
        requests.append(path)
        data = {'ok': True}
        if method == 'POST':
            f = {key: value[0] for key, value in parse_qs(body or '').items()}
            posts.append((path, f))
            if path == '/api/v1/profiles':
                i, n = int(f['id']), int(f['count'])
                doc['profiles'][i - 1] = {'id': i, 'configured': True, 'name': f['name'], 'icon_id': int(f['icon_id']),
                    'zone_icon_ids': [int(f['zone_icon' + str(j)]) for j in range(1, 7)],
                    'motion': {key: float(f[value]) for key, value in [
                        ('left_deg', 'left'), ('right_deg', 'right'), ('speed_deg_s', 'speed'),
                        ('accel_deg_s2', 'accel'), ('dwell_ms', 'dwell')]},
                    'zones': {'count': n, 'boundaries': [float(f['boundary' + str(j)]) for j in range(1, n)],
                              'speeds': [float(f['speed' + str(j)]) for j in range(1, n + 1)],
                              'pauses': [int(f['pause' + str(j)]) for j in range(1, n)]},
                    'active_mask': int(f['active_mask'])}
            if path == '/api/v1/schedule':
                doc['schedule'] = {'enabled': f['enabled'] == '1', 'entries': [
                    {'start_minute': int(f['start' + str(j)]), 'end_minute': int(f['end' + str(j)]),
                     'profile_id': int(f['profile' + str(j)])} for j in range(int(f['count']))]}
            if path == '/api/v1/profiles/select':
                doc['schedule']['enabled'] = False
                doc['selected_profile'] = int(f['id'])
                doc['pending_profile'] = int(f['id'])
            data['pending'] = True
        elif path == '/api/v1/status':
            data = status
        elif path == '/api/v1/live':
            data = {'ok': True, 'position_deg': 0, 'active_profile': doc['active_profile'],
                    'profile_revision': doc['revision']}
        elif path == '/api/v1/profiles':
            data = doc
        elif path == '/api/v1/schedule':
            data = {'ok': True, 'save_pending': doc['save_pending'], 'save_failed': doc['save_failed']}
        elif path == '/api/v1/zones':
            data = {'ok': True, 'safety_min_deg': -90, 'safety_max_deg': 90,
                    'config': doc['profiles'][doc['active_profile'] - 1]['motion'],
                    'zones': doc['profiles'][doc['active_profile'] - 1]['zones']}
        return data

    page.expose_function('__reefTestFetch', api_request)
    bridge = """<script>
    window.fetch = async function(url, options = {}) {
      const result = await window.__reefTestFetch(String(url), options.method || 'GET',
        options.body == null ? '' : String(options.body));
      return new Response(JSON.stringify(result), {status: 200,
        headers: {'Content-Type': 'application/json'}});
    };
    </script>"""
    html = (ROOT / 'web/index.html').read_text(encoding='utf-8')
    page.set_content(html.replace('<head>', '<head>' + bridge, 1))
    page.locator('.profile-card').nth(3).wait_for()
    assert page.locator('.profile-card').count() == 4
    assert page.locator('#profileCards').inner_text().count('Noch nicht konfiguriert') == 2
    if screenshots:
        page.locator('#flowWorkspace').screenshot(path=str(screenshots / f'profiles-{width}.png'))
    page.locator('.profile-card').nth(2).get_by_role('button', name='Profil einrichten').click()
    page.locator('#profileName').fill('Abend')
    page.locator('#profileZoneSpeed5').fill('7.5')
    page.locator('#profileIcon').select_option('6')
    page.locator('#profileZoneIcon5').select_option('7')
    for zone in (1, 2, 3, 4, 5):
        page.locator('#profileZoneButtons').get_by_role('button', name=f'Zone {zone} ', exact=False).click()
    assert page.locator('#profileSaveBtn').is_enabled()
    page.locator('#profileDwell').fill('2000')
    if screenshots:
        page.locator('#profileEditor').screenshot(path=str(screenshots / f'profile-editor-{width}.png'))
    page.locator('#profileSaveBtn').click()
    page.locator('#profileEditor').wait_for(state='hidden')
    assert posts[-1][0] == '/api/v1/profiles'
    assert posts[-1][1]['active_mask'] == '24'
    assert posts[-1][1]['speed5'] == '7.5'
    assert posts[-1][1]['speed1'] == '12'
    assert doc['profiles'][2]['icon_id'] == 6
    assert doc['profiles'][2]['zone_icon_ids'][4] == 7
    assert page.locator('.profile-card').nth(2).locator('.profile-icon').inner_text() == '🐟'
    page.locator('#scheduleTab').click()
    page.locator('#scheduleEnabled').check()
    page.locator('#scheduleSaveBtn').click()
    page.wait_for_function('!commandBusy')
    assert doc['schedule']['enabled'] is True
    assert doc['schedule']['entries'][1]['start_minute'] == 1200
    assert doc['schedule']['entries'][1]['end_minute'] == 480
    assert page.locator('#zoneApplyBtn').is_disabled()
    if screenshots:
        page.locator('#flowWorkspace').screenshot(path=str(screenshots / f'schedule-{width}.png'))
    # Real input events, not internal state mutation: a one-minute overlap is rejected.
    page.locator('.schedule-entry').nth(1).locator('input[type=time]').first.fill('19:59')
    assert page.locator('#scheduleSaveBtn').is_disabled()
    assert 'überlappen' in page.locator('#scheduleValidation').inner_text()
    page.locator('.schedule-entry').nth(1).locator('input[type=time]').first.fill('20:00')
    assert page.locator('#scheduleSaveBtn').is_enabled()
    page.locator('#scheduleTimelineBtn').click()
    assert page.locator('#scheduleTimeline').is_visible()
    assert page.locator('#scheduleTrack > span').count() == 3  # midnight split
    page.locator('#profilesTab').click()
    page.once('dialog', lambda dialog: dialog.accept())
    page.locator('.profile-card').nth(1).get_by_role('button', name='Manuell wählen').click()
    page.wait_for_function('!commandBusy')
    assert doc['schedule']['enabled'] is False
    assert doc['pending_profile'] == 2
    assert 'vorgemerkt' in page.locator('#profilesActive').inner_text()
    assert not any(path == '/api/v1/action' for path, _ in posts), 'profile UI must never implicitly start motor'
    assert page.evaluate('document.documentElement.scrollWidth <= window.innerWidth'), 'horizontal viewport overflow'
    assert not errors, errors
    page.close()
    print(f'PASS: Chromium {width}px: profile edits, POST forms, schedule, overlap, timeline, manual override, no overflow/JS errors')


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--screenshots', type=Path)
    args = parser.parse_args()
    if args.screenshots:
        args.screenshots.mkdir(parents=True, exist_ok=True)
    with sync_playwright() as p:
        launch = {'headless': True, 'args': ['--no-sandbox']}
        if os.environ.get('REEF_CHROMIUM_PATH'):
            launch['executable_path'] = os.environ['REEF_CHROMIUM_PATH']
        browser = p.chromium.launch(**launch)
        for width in (390, 1280):
            exercise(browser, width, args.screenshots)
        browser.close()


if __name__ == '__main__':
    main()
