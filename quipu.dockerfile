FROM ubuntu:latest

LABEL org.opencontainers.image.title="quipu"
LABEL org.opencontainers.image.description="Quipu X.500 Directory System Agent, from Septet, a maintained fork of ISODE"
LABEL org.opencontainers.image.source="https://github.com/carrierdetect/septet"
# No version label: Septet has made no release. See LICENSING.md for terms --
# ISODE is openly available but not public domain, and not an SPDX identifier.

RUN mkdir -p /usr/local/etc/isode-init
RUN mkdir -p /var/db/tmp

# From: https://docs.docker.com/develop/develop-images/dockerfile_best-practices/#run
# "Always combine RUN apt-get update with apt-get install in the same RUN statement."
RUN apt-get update && apt-get install -y build-essential git bison flex
ADD . /isode
WORKDIR /isode

# This seems to be necessary to run the clean target.
ADD config/linux.make config/CONFIG.make

# This is just here to prevent accidentally including pre-built outputs in the Dockerfile.
RUN ./make clean

ADD config/linux.h h/config.h
ADD config/linux.make config/CONFIG.make
ADD config/*.local support/

# It seems that the Makefile is not very intelligent: you still have to make
# everything so you have all the headers. But we can trim down the build by at
# least installing only quipu.
RUN ./make everything && ./make inst-everything

RUN rm -rf /isode
WORKDIR /usr/local/etc/septet/
ADD docker/run.sh /
RUN chmod +x /run.sh

CMD [ "/run.sh" ]
