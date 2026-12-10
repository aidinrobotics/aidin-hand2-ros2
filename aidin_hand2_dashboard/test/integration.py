#!/usr/bin/env python3
"""Isolated ROS/WebSocket/browser integration test (requires websockets and playwright)."""
import asyncio
import json
import os
from pathlib import Path
import signal
import shutil
import subprocess
import time
import urllib.request
import websockets
from ament_index_python.packages import get_package_prefix
from playwright.async_api import async_playwright

PACKAGE = Path(__file__).resolve().parents[1]
OUTPUT = Path(os.environ.get('DASHBOARD_TEST_OUTPUT', '/tmp/aidin-dashboard-test'))
PORT = 18090
URL = f'http://127.0.0.1:{PORT}'
CHROME = os.environ.get('DASHBOARD_CHROME') or shutil.which('chromium') or shutil.which('chromium-browser')
if not CHROME:
    CHROME = next((str(path) for path in (Path.home()/'.cache/ms-playwright').glob('chromium_headless_shell-*/chrome-headless-shell-linux64/chrome-headless-shell')), None)


def merge(target, patch):
    for key, value in patch.items():
        if value is None:
            target.pop(key, None)
        elif key == 'logs':
            target.setdefault('logs', []).extend(value)
        elif isinstance(value, dict):
            merge(target.setdefault(key, {}), value)
        else:
            target[key] = value


class Client:
    def __init__(self, ws):
        self.ws, self.state, self.sequence = ws, {}, 0
        self.bytes = 0

    async def receive(self):
        raw = await asyncio.wait_for(self.ws.recv(), 8)
        self.bytes += len(raw)
        msg = json.loads(raw)
        if msg['type'] == 'state':
            self.state = msg['hands']
        elif msg['type'] == 'patch':
            merge(self.state, msg.get('hands', {}))
        return msg

    async def until(self, predicate, timeout=12):
        deadline = time.monotonic() + timeout
        while not predicate(self.state):
            if time.monotonic() > deadline:
                raise AssertionError('State condition timed out: ' + json.dumps(self.state)[:500])
            await self.receive()

    async def request(self, op, **values):
        self.sequence += 1
        await self.ws.send(json.dumps(dict(id=self.sequence, side='left', op=op, **values)))
        while True:
            msg = await self.receive()
            if msg.get('type') == 'result' and msg.get('id') == self.sequence:
                return msg


async def fixture(op):
    proc = await asyncio.create_subprocess_exec('ros2', 'service', 'call', '/left_hand_control/fixture_'+op,
                                               'std_srvs/srv/Trigger', '{}', stdout=asyncio.subprocess.PIPE,
                                               stderr=asyncio.subprocess.STDOUT)
    output, _ = await asyncio.wait_for(proc.communicate(), 15)
    assert proc.returncode == 0, output.decode()


def cpu_time(pid):
    fields = Path(f'/proc/{pid}/stat').read_text().split()
    return (int(fields[13]) + int(fields[14])) / os.sysconf('SC_CLK_TCK')


async def test(dashboard):
    for _ in range(100):
        try:
            assert urllib.request.urlopen(URL, timeout=.2).status == 200
            break
        except OSError:
            if dashboard.poll() is not None:
                raise AssertionError('Dashboard exited before listening')
            await asyncio.sleep(.1)
    else:
        raise AssertionError('Dashboard HTTP server did not start')
    async with websockets.connect(f'ws://127.0.0.1:{PORT}/ws', origin=URL) as ws:
        c = Client(ws)
        await c.until(lambda s: s.get('left', {}).get('present') and s['left'].get('controllers', {}).get('fresh') and s['left'].get('config'))
        assert not c.state['right']['present']
        assert c.state['left']['metadata']['model'] == 'gen2'
        assert c.state['left']['launch']['auto_home'] == 'false'
        assert not (await c.request('pose', pose='zero'))['ok']
        assert (await c.request('home'))['ok']
        assert (await c.request('run'))['ok']
        await c.until(lambda s: s['left']['lifecycle'] == 2 and s['left']['homing_state'] == 1)
        assert not (await c.request('pose', pose='v'))['ok'], 'Locked pose must be rejected'
        assert (await c.request('unlock'))['ok']
        assert (await c.request('pose', pose='v'))['ok']
        assert (await c.request('pose', pose='zero'))['ok']
        values = {'joint_position.filter_enabled': False, 'joint_position.cutoff_freq': 150., 'joint_position.deadband': .001}
        result = await c.request('set_parameters', group='joint_position', values=values)
        assert not result['ok'] and '100 Hz' in result['message']
        await asyncio.sleep(.1)
        assert c.state['left']['config']['joint_position.filter_enabled'] is True, 'Rejected group must not partially apply'
        values['joint_position.cutoff_freq'] = 15.
        assert (await c.request('set_parameters', group='joint_position', values=values))['ok']
        await c.until(lambda s: s['left']['config']['joint_position.cutoff_freq'] == 15.)
        assert c.state['left']['config']['joint_position.filter_enabled'] is False
        assert not (await c.request('switch_controller', controller='customer_controller'))['ok']
        assert (await c.request('switch_controller', controller='joint_impedance_controller'))['ok']
        await c.until(lambda s: s['left']['controllers']['active'] == 'joint_impedance_controller')
        await fixture('chain')
        await c.until(lambda s: bool(s['left']['controllers']['chained_by']))
        assert not (await c.request('pose', pose='v'))['ok']
        assert not (await c.request('switch_controller', controller='joint_position_controller'))['ok']
        await fixture('chain')
        await c.until(lambda s: not s['left']['controllers']['chained_by'])
        assert (await c.request('switch_controller', controller='joint_position_controller'))['ok']
        start = time.monotonic()
        start_cpu, start_bytes = cpu_time(dashboard.pid), c.bytes
        while time.monotonic() - start < 3:
            await c.receive()
        duration = time.monotonic() - start
        stats = {'one_browser_cpu_percent': round((cpu_time(dashboard.pid)-start_cpu)/duration*100, 2),
                 'websocket_bytes_per_second': round((c.bytes-start_bytes)/duration)}
        print('MEASUREMENTS', json.dumps(stats), flush=True)
        (OUTPUT/'measurements.json').write_text(json.dumps(stats, indent=2))
        await browser_test()
        await fixture('fault')
        await c.until(lambda s: s['left']['lifecycle'] == 3)
        assert c.state['left']['actuators']['0']['error'] == 'OverCurrentError'
        await c.until(lambda s: 'E507' in s['left'].get('alert_message', ''))
        assert '\n' not in c.state['left']['alert_message'] and 'Diagnostics' not in c.state['left']['alert_message']
        assert (await c.request('clear_fault'))['ok']
        await fixture('quiet')
        await c.until(lambda s: not s['left']['present'])
        assert not (await c.request('run'))['ok']
        await fixture('quiet')
        await c.until(lambda s: s['left']['present'])
        logs = await c.request('get_log')
        assert logs['ok'] and any('Fixture received pose' in row['message'] for row in logs['data'])
    # No browser: diagnostics subscriptions should be gone, logs still retained.
    await asyncio.sleep(.2)
    proc = await asyncio.create_subprocess_exec('ros2','topic','info','/left_diagnostics_broadcaster/hand_diagnostics',
                                               stdout=asyncio.subprocess.PIPE, stderr=asyncio.subprocess.STDOUT)
    output, _ = await proc.communicate()
    assert 'Subscription count: 0' in output.decode(), output.decode()
    start_cpu, start = cpu_time(dashboard.pid), time.monotonic()
    await asyncio.sleep(2)
    print('IDLE_CPU_PERCENT', round((cpu_time(dashboard.pid)-start_cpu)/(time.monotonic()-start)*100,2), flush=True)
    try:
        async with websockets.connect(f'ws://127.0.0.1:{PORT}/ws', origin='http://unrelated.example'):
            raise AssertionError('Cross-origin control connection accepted')
    except websockets.exceptions.InvalidStatus as error:
        assert error.response.status_code == 403
    print('PASS: WebSocket operations, atomic parameters, chain protection, stale hand, logs, origin and idle subscription', flush=True)


async def wait_js(page, expression):
    for _ in range(150):
        if await page.evaluate(expression):
            return
        await asyncio.sleep(.1)
    raise AssertionError('Browser condition timed out: ' + expression)


async def browser_test():
    async with async_playwright() as p:
        browser = await p.chromium.launch(executable_path=CHROME, headless=True, args=['--no-sandbox'])
        page = await browser.new_page(viewport={'width':1440,'height':900})
        errors=[]
        page.on('pageerror', lambda error: errors.append(str(error)))
        await page.goto(URL)
        await wait_js(page, "document.querySelector('#actuators').children.length === 16")
        await wait_js(page, "!document.querySelector('#stop').disabled")
        assert await page.locator('#right-tab').is_disabled()
        await page.screenshot(path=str(OUTPUT/'running-1440.png'), full_page=True)
        assert await page.evaluate('document.documentElement.scrollHeight <= innerHeight'), '1440x900 must fit without page scroll'
        await page.locator('#group').select_option('joint_position')
        cutoff = page.locator('[data-parameter="joint_position.cutoff_freq"]')
        await cutoff.fill('150')
        await page.locator('#apply').click()
        await wait_js(page, "document.querySelector('#parameter-result').textContent.includes('100 Hz')")
        assert await cutoff.input_value() == '150', 'Rejected draft must remain editable'
        await cutoff.fill('20')
        await page.locator('#apply').click()
        await wait_js(page, "document.querySelector('#changes').textContent === ''")
        await page.locator('#launch').click()
        assert await page.locator('#launch-values').is_visible()
        assert 'tactile_included' in await page.locator('#launch-values').inner_text()
        await page.locator('#launch').click()
        await page.locator('#group').select_option('common')
        assert await page.locator('[data-parameter="max_effort"]').count() == 16
        await page.screenshot(path=str(OUTPUT/'common-1440.png'),full_page=True)
        await page.locator('.array-heading input').fill('1200')
        await page.get_by_role('button', name='Set all').click()
        assert all(value == '1200' for value in await page.locator('[data-parameter="max_effort"]').evaluate_all('(items) => items.map(i => i.value)'))
        await page.locator('#revert').click()
        await page.locator('#stop').click()
        await wait_js(page, "!document.querySelector('#home').disabled")
        await fixture('home_fail')
        await page.locator('#home').click()
        await wait_js(page, "document.querySelector('#home span').textContent === 'Home timed out'")
        await page.screenshot(path=str(OUTPUT/'home-timeout-1440.png'),full_page=True)
        assert await page.locator('#request-result').is_hidden(), 'Wrapper errors must not be duplicated in a toast'
        assert await page.locator('#run').is_disabled()
        assert not await page.locator('#clear_fault').is_disabled()
        await page.locator('#clear_fault').click()
        await wait_js(page, "!document.querySelector('#home').disabled")
        await fixture('home_fail')
        await page.locator('#home').click()
        await wait_js(page, "document.querySelector('#home span').textContent === 'Homed'")
        await page.locator('#run').click()
        await wait_js(page, "!document.querySelector('#unlock').disabled")
        await page.context.set_offline(True)
        await page.evaluate('socket.close()')
        await wait_js(page, "!document.querySelector('#connection').hidden")
        assert await page.locator('#stop').is_disabled()
        await page.context.set_offline(False)
        await wait_js(page, "document.querySelector('#connection').hidden && !document.querySelector('#stop').disabled")
        await page.locator('#clear-log').click()
        assert await page.locator('.log-line').count() == 0
        async with page.expect_download() as download:
            await page.locator('#save').click()
        assert (await download.value).suggested_filename.startswith('aidin_hand2_left_')
        await page.locator('#collapse').click()
        assert await page.locator('#log-lines').is_hidden()
        await page.set_viewport_size({'width':1280,'height':800})
        await page.screenshot(path=str(OUTPUT/'running-1280.png'),full_page=True)
        assert not errors, errors
        await browser.close()
    print('PASS: browser layout, parameters, launch values, logs and save', flush=True)


def main():
    os.environ['ROS_DOMAIN_ID']='177'
    os.environ['ROS_LOCALHOST_ONLY']='1'
    os.environ['ROS_LOG_DIR']=str(OUTPUT/'ros-logs')
    OUTPUT.mkdir(exist_ok=True,parents=True)
    fake_log=(OUTPUT/'fake.log').open('w')
    node_log=(OUTPUT/'dashboard.log').open('w')
    processes=[]
    try:
        fake=subprocess.Popen(['python3',str(PACKAGE/'test/fake_hand.py')],stdout=fake_log,stderr=subprocess.STDOUT)
        processes.append(fake)
        dashboard=subprocess.Popen([str(Path(get_package_prefix('aidin_hand2_dashboard'))/'lib/aidin_hand2_dashboard/aidin_hand2_dashboard'),
                                    '--ros-args','-p',f'port:={PORT}'],stdout=node_log,stderr=subprocess.STDOUT)
        processes.append(dashboard)
        asyncio.run(test(dashboard))
    finally:
        for process in reversed(processes):
            if process.poll() is None:
                process.send_signal(signal.SIGINT)
                try:
                    process.wait(timeout=8)
                except subprocess.TimeoutExpired:
                    process.kill()
                    process.wait()
                    raise AssertionError('Process did not shut down cleanly: ' + str(process.args))
        fake_log.close()
        node_log.close()


if __name__ == '__main__':
    main()
