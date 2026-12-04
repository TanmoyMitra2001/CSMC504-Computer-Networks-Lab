from mininet.topo import Topo
from mininet.net import Mininet
from mininet.node import Controller, OVSKernelSwitch
from mininet.link import TCLink
from mininet.cli import CLI
from mininet.log import setLogLevel, info

class CongestionTopo(Topo):
    def build(self):
        # Hosts
        h1 = self.addHost('h1', ip='10.0.0.1/24')
        h2 = self.addHost('h2', ip='10.0.0.2/24')

        # Switch
        s1 = self.addSwitch('s1', cls=OVSKernelSwitch)

        # TCLinks - low bandwidth forces congestion when iperf runs at high rate
        # 10 Mbps is far below the ~1 Gbps demand of a bulk TCP transfer
        # 10 ms delay makes RTT and congestion-window dynamics easy to observe
        # 0 % loss by default (you can raise it slightly if you want more drops)
        self.addLink(h1, s1, cls=TCLink,
                     bw=10,          # Mbps <- bottleneck
                     delay='10ms',
                     loss=0,
                     max_queue_size=100)
        self.addLink(h2, s1, cls=TCLink,
                     bw=10,
                     delay='10ms',
                     loss=0,
                     max_queue_size=100)

def run():
    topo = CongestionTopo()
    net = Mininet(topo=topo,
                  link=TCLink,
                  controller=Controller,
                  switch=OVSKernelSwitch,
                  autoSetMacs=True)
    net.start()

    info('* Topology ready. Useful commands:\n')
    info('   h2 iperf -s &\n')
    info('   h1 iperf -c 10.0.0.2 -t 30 -i 1\n')
    info('   (or wireshark on h1-eth0 / s1-eth1 while the transfer runs)\n')

    CLI(net)
    net.stop()

if __name__ == '__main__':
    setLogLevel('info')
    run()