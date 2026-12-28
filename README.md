# Milivps

i think best way to run this server is to run it as a unprivileged user so that a vulnerability can't take over your vps
but at the same time other users can't see your config

DON'T FORGET TO SAY:

this is made to use as less RAM as possible without adding too much latency (but less RAM is the number 1 priority so it may have a lot of read operations)

no multi thread for now (ONE THREAD DON'T FORGET)

made for small homelabs so not fucking datacenters

for now (beta verion) this project is more like
a write config and data structures before startup
for now there are not enough endpoints to make significant changes live

don't forget to put a disclamer at top of the readme : this is a rough version and may throw a lot of confusing logs or error codes. I am planning to solve that in the future
