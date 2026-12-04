
from mininet.topo import Topo
from mininet.net import Mininet
from mininet.node import Controller
from mininet.cli import CLI


class TreeTopology(Topo):

    def build(self):

        # Create 7 switches
        s1 = self.addSwitch('s1')
        s2 = self.addSwitch('s2')
        s3 = self.addSwitch('s3')
        s4 = self.addSwitch('s4')
        s5 = self.addSwitch('s5')
        s6 = self.addSwitch('s6')
        s7 = self.addSwitch('s7')

        # Create 8 hosts
        hosts = {}

        for i in range(1, 9):
            hosts[i] = self.addHost(
                'h{}'.format(i),
                ip='10.0.0.{}/8'.format(i)
            )

        # Connect the switches
        self.addLink(s1, s2)
        self.addLink(s1, s3)

        self.addLink(s2, s4)
        self.addLink(s2, s5)

        self.addLink(s3, s6)
        self.addLink(s3, s7)

        # Connect hosts to leaf switches
        self.addLink(s4, hosts[1])
        self.addLink(s4, hosts[2])

        self.addLink(s5, hosts[3])
        self.addLink(s5, hosts[4])

        self.addLink(s6, hosts[5])
        self.addLink(s6, hosts[6])

        self.addLink(s7, hosts[7])
        self.addLink(s7, hosts[8])


if __name__ == '__main__':

    topo = TreeTopology()

    net = Mininet(
        topo=topo,
        controller=Controller
    )

    net.start()

    print("\nTree topology created successfully!")
    print("Testing network connectivity...\n")

    net.pingAll()

    CLI(net)

    net.stop()