declare module 'message_keys' {
  const messageKeys: Record<string, number>;
  export = messageKeys;
}

interface PebbleEvents {
  appmessage: { payload?: Record<string, number | string> };
  ready: unknown;
  showConfiguration: unknown;
  webviewclosed: { response?: string };
}

interface PebbleSourcePacket {
  instances?: Array<{ properties?: Record<string, { shortText?: { text?: string } }> }>;
}

declare const Pebble: {
  addEventListener<Event extends keyof PebbleEvents>(
    event: Event,
    listener: (data: PebbleEvents[Event]) => void
  ): void;
  getActiveWatchInfo?(): import('@rebble/clay').PebbleActiveWatchInfo;
  openURL(url: string): void;
  sendAppMessage(
    payload: Record<string, number | string>,
    success: () => void,
    failure: (error: unknown) => void
  ): void;
  subscribeToSource?(options: {
    category: string;
    item: string;
    limit?: number;
    properties?: string[];
    onData: (packet: PebbleSourcePacket) => void;
    onError: (error: { code: string | number }) => void;
  }): { unsubscribe(): void };
};
