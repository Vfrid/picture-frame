import {randomBytes} from 'node:crypto';
// Run this on your own computer. Copy the output into the FRAME_TOKEN secret
// in your Supabase dashboard. Keep it out of source, screenshots and chat.
console.log(randomBytes(32).toString('hex'));
