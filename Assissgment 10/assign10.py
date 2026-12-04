#!/usr/bin/env python
from mininet.topo import Topo
from mininet.net import Mininet
from mininet.node import Node
from mininet.log import setLogLevel, info
from mininet.cli import CLI

class LinuxRouter(Node):
def config(self, **params):
super(LinuxRouter, self).config(**params)
self.cmd('sysctl net.ipv4.ip_forward=1')
def terminate(self):
self.cmd('sysctl net.ipv4.ip_forward=0')
super(LinuxRouter, self).terminate()

class NetworkTopo(Topo):
def build(self, **_opts):
r1 = self.addHost('r1', cls=LinuxRouter, ip='10.1.1.1/24')
r2 = self.addHost('r2', cls=LinuxRouter, ip='10.2.2.1/24')
r3 = self.addHost('r3', cls=LinuxRouter, ip='10.3.3.1/24')

s1 = self.addSwitch('s1')
s3 = self.addSwitch('s3')

h1a = self.addHost('h1a', ip='10.1.1.2/24', defaultRoute='via 10.1.1.1')
h3a = self.addHost('h3a', ip='10.3.3.2/24', defaultRoute='via 10.3.3.1')

self.addLink(s1, r1, intfName2='r1-eth1', params2={'ip': '10.1.1.1/24'})
self.addLink(h1a, s1)
self.addLink(s3, r3, intfName2='r3-eth1', params2={'ip': '10.3.3.1/24'})
self.addLink(h3a, s3)

# Triangle links
self.addLink(r1, r2, intfName1='r1-eth2', intfName2='r2-eth2',
params1={'ip': '10.12.0.1/30'}, params2={'ip': '10.12.0.2/30'})
self.addLink(r2, r3, intfName1='r2-eth3', intfName2='r3-eth2',
params1={'ip': '10.23.0.1/30'}, params2={'ip': '10.23.0.2/30'})
self.addLink(r1, r3, intfName1='r1-eth3', intfName2='r3-eth3',
params1={'ip': '10.13.0.1/30'}, params2={'ip': '10.13.0.2/30'})

def run():
topo = NetworkTopo()
net = Mininet(topo=topo)
net.start()
CLI(net)
net.stop()

if _name_ == '_main_':
setLogLevel('info')
run()