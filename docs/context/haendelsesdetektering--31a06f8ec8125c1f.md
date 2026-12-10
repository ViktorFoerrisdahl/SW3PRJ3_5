# haendelsesdetektering.png

> Genereret fil. Ret originalen, ikke denne kopi.

- Kilde: [Construction/haendelsesdetektering.png](../Construction/haendelsesdetektering.png)
- SHA-256: `473a642a3212c724e0bbe0f424ce6950587eb9ac0a3db58398551337c0b41fca`
- Status: billede med OCR

> OCR markerer 87 af 449 ord som usikre; sammenhold dem med den viste illustration.
> OCR gengiver tekst, ikke pile, geometri eller relationer. Brug den viste illustration til visuel information.

---

![haendelsesdetektering.png](../Construction/haendelsesdetektering.png)

## Billedtekst (OCR)

```text
UML Hændelsesdetektering
RingBuffer
EventDetector
EventQueue
mutex : mutex
ring buffer
const RingBuffers
mutex_: mutex
EventQueues
ev
condition variable any
ev
condition variable any
output |
vector:
ame>
queue_: deque<DetectedEvent>
data!
config_
DetectorConfig
write : uinted_t
window,
frames_
uint32 t
max size
size t
+
sample rate
uint32 t
pair frames
uint32
t
dropped_
uinted_t
anchors_
deque<TIME_ANCHOR>
pre frames |
uint32 t
valid from frame
uint64 |
©
t
post_frames_
uint32_
©
t
EventQueue (max size:
size t)
holdoff frames |
uint32 t
push (ev:
DetectedEvent ss):
void
warmup
ames_
uint32 t
pop (st
stop token): optional<DetectedEvent>
limit : array<int64 t, 2>
RingBuffer (capacity: size t, sample rate: uint32 t)
tryPop () :
optional<DetectedEvent>
de
array<DcRemover,
2>
write (frames:
const Frame*,
n
size |
void
rms_
array<SlidingRms,
2>
size(): size_t
addTimeAnchor (frame: uinté4_t, t ns: inté4_t): void
read!
uint64 t
dropped(): uint64 t
resetTimeAnchors (from fram
uint64 |
void
writeIndex ():
uint64
warmup le:
—
uint32
State
wai
ames (min wr:
index: uintéd_t,
st: stop token): uint!
at
tate |
ames (start: win
©
t
trigger_
uinted_t
cop:
4 t, count: size_t, dst: Frame*): bool
bool
first_channel_
int
timestamps (frame: uinté4 t, t_ns: intéd |
pair_deadline_
uintéd_t
FitLocked (frame: uint64 t, t ns: inté4_t): bool
holdoff until
uint64 t
next seg : uint32
t
chunk_: vector<Frame>
>
events_sent_
atomiccuintéd_t>
events discarded
atomiccuintéd_t>
unpaired _triggers_
atomic<uintéd_t>
resyncs_
tomic<uint64 t>
thread
jthread
EventDetector (ring buffer: const RingBuffers,
outpu
EventQueues,
config: const DetectorConfigs)
~EventDetector (}
tart():
void
top)
void
processAvailable(): void
©
t
eventsSent (): uint64 |
©
t
eventsDiscarded(): uint64 |
unpairedTriggers(): uint64 t
resynes(): uint64 t
run (st
stop token): void
proces:
‘rame(f: uinté4_t,
me: const
ames) :
void
extractAndSend() :
void
resync(new_read: uint64 t): void
«struct»
DetectorConfig
«enumeration»
EventDetector:
tate
DcRemover
SlidingRms
node i
uint16
sample rate: uin!
t32 t
Listening
int
squares_
vector<intéd_t>
sample_shift: int
Ww
i:
ngsecond
ace_
inted_t
pos |
size t
threshold raw: array<double, 2>
Ww
ngPost
bool
initialized_
count |
size t
rms window ms: double
sum |
inted_t
pair window ms: double
pre ms:
double
'cRemover (k: int)
process(x: int32 t): int32 t
SlidingRms (window frames: uint32 t)
post ms: double
reset ():
void
holdoff ms: double
push(x: int32 t): void
de shift k: int
sum(): inté4_t
©
chunk frames: uint32_
t
full(}: bool
max queued events: uint32_¢
reset ():
void
©
msToFrames(ms: double): uint32 t
t
Common
«struct»
«struct»
Frame
DetectedEvent
+ ch: int32 t[2]
node i
uint16e |
event seg: uint32 t
«struct»
sample rate: uint32 t
FramesJsonRW
t first ns: int64 t
trigger offset: uint32 t
<-
frames:
vector<Frame>
+ write (frames:
const vector<Frame>é,
t
values,
allocator: MemoryPoolAllocator<>s
void
void
json_io(io: Json Ios):
+ read (frames:
vector<Frame>é,
from:
const Values):
void
```
