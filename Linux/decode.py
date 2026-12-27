#!/usr/bin/python3
# SPDX-License-Identifier: GPL-2.0-or-later
# The GNOME shell owns this subprocess. Only one requested frame is outstanding.
import sys,os,gi,signal
gi.require_version('Gst','1.0')
gi.require_version('GstApp','1.0')
from gi.repository import Gst,GstApp
from pathlib import Path
src,w,h,cache=sys.argv[1:]
w,h=int(w),int(h)
Gst.init(None)
pipeline=Gst.ElementFactory.make('playbin')
sink=Gst.ElementFactory.make('appsink')
sink.set_property('caps',Gst.Caps.from_string(f'video/x-raw,format=RGB,width={w},height={h},pixel-aspect-ratio=1/1'))
for k,v in [('max-buffers',1),('drop',True),('sync',True),('wait-on-eos',False),('enable-last-sample',False)]:sink.set_property(k,v)
pipeline.set_property('video-sink',sink)
pipeline.set_property('audio-sink',Gst.ElementFactory.make('fakesink'))
pipeline.set_property('uri',Path(src).as_uri())
bus=pipeline.get_bus()
playing=False
signal.signal(signal.SIGPIPE,signal.SIG_DFL)
for command in sys.stdin.buffer:
    if command==b'P\n':
        pipeline.set_state(Gst.State.PAUSED);playing=False;continue
    if not playing:
        pipeline.set_state(Gst.State.PLAYING);playing=True
    for attempt in range(120):
        sample=sink.try_pull_sample(200000000)
        if sample:
            b=sample.get_buffer()
            if b.get_size()!=w*h*3:raise RuntimeError('RGB frame length')
            with open(cache,'wb') as out:out.write(b.extract_dup(0,b.get_size()))
            print(b.pts,flush=True)
            break
        msg=bus.pop_filtered(Gst.MessageType.ERROR|Gst.MessageType.EOS)
        if msg and msg.type==Gst.MessageType.ERROR:raise RuntimeError(msg.parse_error()[0])
        if sink.is_eos() or msg:
            if not pipeline.seek_simple(Gst.Format.TIME,Gst.SeekFlags.FLUSH|Gst.SeekFlags.KEY_UNIT,0):raise RuntimeError('loop')
    else:raise RuntimeError('Decoder timeout')
pipeline.set_state(Gst.State.NULL)
