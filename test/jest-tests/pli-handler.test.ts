import * as nodeDataChannel from '../../src/lib/index';

afterAll(() => {
  // Release native peer/track callbacks after the local SRTP exchange.
  nodeDataChannel.cleanup();
});

describe('PliHandler', () => {
  test('invokes the PLI callback when a PLI message is received', async () => {
    const senderPeer = new nodeDataChannel.PeerConnection('PLI sender', { iceServers: [] });
    const receiverPeer = new nodeDataChannel.PeerConnection('PLI receiver', { iceServers: [] });
    let pliCallbackCalled = false;
    const pliHandler = new nodeDataChannel.PliHandler(() => {
      pliCallbackCalled = true;
    });
    const audio = new nodeDataChannel.Audio('audio', 'SendOnly');
    audio.addOpusCodec(111);
    audio.addSSRC(1234, 'sender');
    const sender = senderPeer.addTrack(audio);

    try {
      await new Promise<void>((resolve, reject) => {
        senderPeer.onLocalDescription((sdp, type) => receiverPeer.setRemoteDescription(sdp, type));
        receiverPeer.onLocalDescription((sdp, type) => senderPeer.setRemoteDescription(sdp, type));
        senderPeer.onLocalCandidate((candidate, mid) =>
          receiverPeer.addRemoteCandidate(candidate, mid),
        );
        receiverPeer.onLocalCandidate((candidate, mid) =>
          senderPeer.addRemoteCandidate(candidate, mid),
        );
        receiverPeer.onTrack((track) => track.setMediaHandler(pliHandler));
        sender.onOpen(resolve);
        sender.onError((error) => reject(new Error(error)));
        senderPeer.setLocalDescription();
      });

      // Send a PLI (Picture Loss Indication) RTCP message from the sender to the receiver.
      // The RTCP feedback header carries payload type 206 (PLI) and feedback message type 1.
      const pli = Buffer.alloc(20);
      pli[0] = 0x81; // version 2, padding 0, report count 1 (PLI)
      pli[1] = 206; // payload type: PLI
      pli.writeUInt16BE(2, 2); // length
      pli.writeUInt32BE(1234, 4); // timestamp
      pli.writeUInt32BE(1234, 8); // packet sender SSRC
      pli.writeUInt32BE(1234, 12); // media source SSRC
      expect(sender.sendMessageBinary(pli)).toBe(true);

      const deadline = Date.now() + 5000;
      while (!pliCallbackCalled && Date.now() < deadline) {
        await new Promise((resolve) => setTimeout(resolve, 10));
      }
      expect(pliCallbackCalled).toBe(true);
    } finally {
      senderPeer.close();
      receiverPeer.close();
    }
  }, 15000);
});
