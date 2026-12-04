```python
from mininet.topo import Topo
from mininet.net import Mininet
from mininet.node import OVSSwitch, Controller
from mininet.cli import CLI
from mininet.log import setLogLevel


class CustomTreeTopo(Topo):

    def build(self):

        # Root switch
        root = self.addSwitch('s1')

        host_count = 1
        switch_count = 2

        # Create 4 level-1 switches
        for i in range(4):

            level1 = self.addSwitch('s' + str(switch_count))
            switch_count += 1

            # Connect level-1 switch to root
            self.addLink(root, level1)

            # Create 3 leaf switches under each level-1 switch
            for j in range(3):

                leaf = self.addSwitch('s' + str(switch_count))
                switch_count += 1

                # Connect leaf switch to level-1 switch
                self.addLink(level1, leaf)

                # Create one host for each leaf switch
                host = self.addHost('h' + str(host_count))
                host_count += 1

                # Connect host to leaf switch
                self.addLink(leaf, host)


def run():

    topo = CustomTreeTopo()

    net = Mininet(
        topo=topo,
        switch=OVSSwitch,
        controller=Controller
    )

    net.start()

    print("\nCustom Tree Topology Started Successfully!")
    print("Total Switches: 17")
    print("Total Hosts: 12")

    CLI(net)

    net.stop()


if __name__ == '__main__':
    setLogLevel('info')
    run()
```