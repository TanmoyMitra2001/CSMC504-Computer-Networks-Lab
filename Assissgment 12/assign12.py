from mininet.topo import Topo
from mininet.net import Mininet
from mininet.node import Controller, OVSKernelSwitch
from mininet.link import TCLink
from mininet.cli import CLI
from mininet.log import setLogLevel

class ChatTopo(Topo):
    def build(self):
        h1 = self.addHost('h1', ip='10.0.0.1/24')   # Server
        h2 = self.addHost('h2', ip='10.0.0.2/24')
        h3 = self.addHost('h3', ip='10.0.0.3/24')
        h4 = self.addHost('h4', ip='10.0.0.4/24')

        s1 = self.addSwitch('s1')

        self.addLink(h1, s1, cls=TCLink, bw=100, delay='1ms')
        self.addLink(h2, s1, cls=TCLink, bw=100, delay='1ms')
        self.addLink(h3, s1, cls=TCLink, bw=100, delay='1ms')
        self.addLink(h4, s1, cls=TCLink, bw=100, delay='1ms')

def run():
    topo = ChatTopo()
    net = Mininet(topo=topo, link=TCLink, controller=Controller, switch=OVSKernelSwitch)
    net.start()
    print("* Topology ready")
    print("h1 = server (10.0.0.1)")
    print("h2, h3, h4 = clients")
    CLI(net)
    net.stop()

if _name_ == '_main_':
    setLogLevel('info')
    run()